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

#ifndef TRAINTASTIC_CLIENT_UTILS_CRASHDUMP_HPP
#define TRAINTASTIC_CLIENT_UTILS_CRASHDUMP_HPP

#ifdef WIN32

#include <filesystem>

/**
 * \brief Write a minidump into \p directory when the client crashes.
 *
 * Keeps the newest \p keep dumps in \p directory, older ones are removed.
 */
void installCrashDumpHandler(const std::filesystem::path& directory, size_t keep = 10);

#endif

#endif
