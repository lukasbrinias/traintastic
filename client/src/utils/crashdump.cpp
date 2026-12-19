/**
 * This file is part of Traintastic,
 * see <https://github.com/traintastic/traintastic>.
 *
 * Copyright (C) 2026 Lukas Brinias
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include "crashdump.hpp"

#ifdef WIN32

#include <algorithm>
#include <csignal>
#include <cwchar>
#include <string>
#include <vector>
#include <windows.h>
#include <dbghelp.h>

// Microsoft advises to call MiniDumpWriteDump from a separate process, or else from
// a dedicated thread, so the stack of the crashed thread isn't used. The dump thread
// is started at installation and waits until the exception filter wakes it up.

namespace {

std::wstring dumpDirectory;
HANDLE crashEvent = nullptr;
HANDLE doneEvent = nullptr;
EXCEPTION_POINTERS* crashExceptionPointers = nullptr;
DWORD crashThreadId = 0;
LONG crashed = 0;

DWORD WINAPI dumpThread(LPVOID)
{
  WaitForSingleObject(crashEvent, INFINITE);

  SYSTEMTIME time;
  GetLocalTime(&time);
  wchar_t filename[32 + 1];
  swprintf(filename, sizeof(filename) / sizeof(filename[0]), L"%04u%02u%02u-%02u%02u%02u-%lu.dmp",
    time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond, GetCurrentProcessId());
  const std::wstring path = dumpDirectory + L"\\" + filename;

  HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if(file != INVALID_HANDLE_VALUE)
  {
    MINIDUMP_EXCEPTION_INFORMATION exceptionInformation;
    exceptionInformation.ThreadId = crashThreadId;
    exceptionInformation.ExceptionPointers = crashExceptionPointers;
    exceptionInformation.ClientPointers = FALSE;

    MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file,
      static_cast<MINIDUMP_TYPE>(MiniDumpWithIndirectlyReferencedMemory | MiniDumpWithThreadInfo),
      crashExceptionPointers ? &exceptionInformation : nullptr, nullptr, nullptr);

    CloseHandle(file);
  }

  SetEvent(doneEvent);
  return 0;
}

void writeDump(EXCEPTION_POINTERS* exceptionPointers)
{
  if(InterlockedExchange(&crashed, 1) == 0) // first crash only
  {
    crashExceptionPointers = exceptionPointers;
    crashThreadId = GetCurrentThreadId();
    SetEvent(crashEvent);
    WaitForSingleObject(doneEvent, 60000);
  }
}

LONG WINAPI unhandledExceptionFilter(EXCEPTION_POINTERS* exceptionPointers)
{
  writeDump(exceptionPointers);
  return EXCEPTION_CONTINUE_SEARCH; // Windows Error Reporting handles the crash as before
}

// abort(), which qFatal() and std::terminate() end in, raises SIGABRT and then fails
// fast, which skips the unhandled exception filter. The dump has no exception record;
// the stack of the aborting thread is in it.
void abortHandler(int)
{
  writeDump(nullptr);
}

void removeOldDumps(const std::filesystem::path& directory, size_t keep)
{
  std::error_code ec;
  std::vector<std::filesystem::path> dumps;
  for(const auto& entry : std::filesystem::directory_iterator(directory, ec))
  {
    if(entry.is_regular_file(ec) && entry.path().extension() == ".dmp")
    {
      dumps.emplace_back(entry.path());
    }
  }
  if(dumps.size() > keep)
  {
    std::sort(dumps.begin(), dumps.end()); // file names start with date and time
    for(size_t i = 0; i < dumps.size() - keep; i++)
    {
      std::filesystem::remove(dumps[i], ec);
    }
  }
}

}

void installCrashDumpHandler(const std::filesystem::path& directory, size_t keep)
{
  std::error_code ec;
  std::filesystem::create_directories(directory, ec);
  if(ec)
  {
    return;
  }

  removeOldDumps(directory, keep);

  dumpDirectory = directory.wstring();
  crashEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  doneEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  if(!crashEvent || !doneEvent)
  {
    return;
  }

  HANDLE thread = CreateThread(nullptr, 0, dumpThread, nullptr, 0, nullptr);
  if(!thread)
  {
    return;
  }
  CloseHandle(thread);

  SetUnhandledExceptionFilter(unhandledExceptionFilter);
  std::signal(SIGABRT, abortHandler);
}

#endif
