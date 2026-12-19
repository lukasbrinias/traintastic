/**
 * server/src/hardware/protocol/xpressnet/iohandler/tcpiohandler.cpp
 *
 * This file is part of the traintastic source code.
 *
 * Copyright (C) 2021-2024 Reinder Feenstra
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

#include "tcpiohandler.hpp"
#include <algorithm>
#include <boost/asio/write.hpp>
#include "../kernel.hpp"
#include "../messages.hpp"
#include "../../../../core/eventloop.hpp"
#include "../../../../log/log.hpp"
#include "../../../../log/logmessageexception.hpp"

namespace XpressNet {

TCPIOHandler::TCPIOHandler(Kernel& kernel, std::string hostname, uint16_t port)
  : HardwareIOHandler(kernel)
  , m_hostname{std::move(hostname)}
  , m_port{port}
  , m_socket{m_kernel.ioContext()}
  , m_responseTimer{m_kernel.ioContext()}
{
  m_extraHeader = true;
}

TCPIOHandler::~TCPIOHandler()
{
  assert(!m_socket.is_open());
}

void TCPIOHandler::start()
{
  boost::system::error_code ec;

  m_endpoint.port(m_port);
  m_endpoint.address(boost::asio::ip::make_address(m_hostname, ec));
  if(ec)
    throw LogMessageException(LogMessage::E2003_MAKE_ADDRESS_FAILED_X, ec);

  m_socket.async_connect(m_endpoint,
    [this](const boost::system::error_code& err)
    {
      if(!err)
      {
        m_socket.set_option(boost::asio::socket_base::linger(true, 0));
        m_socket.set_option(boost::asio::ip::tcp::no_delay(true));

        m_connected = true;

        read();
        write();

        m_kernel.started();
      }
      else if(err != boost::asio::error::operation_aborted)
      {
        EventLoop::call(
          [this, err]()
          {
            Log::log(m_kernel.logId, LogMessage::E2005_SOCKET_CONNECT_FAILED_X, err);
            m_kernel.error();
          });
      }
    });
}

void TCPIOHandler::stop()
{
  boost::system::error_code ec;
  m_responseTimer.cancel();
  m_socket.cancel(ec);
  m_socket.close(ec);
  // ignore errors
  m_connected = false;
  m_waitingForResponse = false;
}

void TCPIOHandler::read()
{
  m_socket.async_read_some(boost::asio::buffer(m_readBuffer.data() + m_readBufferOffset, m_readBuffer.size() - m_readBufferOffset),
    [this](const boost::system::error_code& ec, std::size_t bytesTransferred)
    {
      if(!ec)
      {
        processRead(bytesTransferred);
        read();
      }
      else if(ec != boost::asio::error::operation_aborted)
      {
        EventLoop::call(
          [this, ec]()
          {
            Log::log(m_kernel.logId, LogMessage::E2008_SOCKET_READ_FAILED_X, ec);
            m_kernel.error();
          });
      }
    });
}

void TCPIOHandler::write()
{
  if(m_writeBufferOffset == 0 || !m_connected || m_waitingForResponse)
  {
    return;
  }

  // The interface takes one command at a time: until it has answered, no other
  // command may be sent, unless the answer is 5 seconds overdue (Lenz LAN/USB
  // interface 23151 manual, 1.3). Commands sent back to back are rejected with
  // "01 01", even in separate TCP segments.
  const size_t extraHeaderSize = m_extraHeader ? 2 : 0;
  const auto* message = reinterpret_cast<const Message*>(m_writeBuffer.data() + extraHeaderSize);
  const size_t length = std::min({m_writeBufferOffset, extraHeaderSize + message->size(), m_sendBuffer.size()});

  // Take the command out of the write buffer now, its answer can arrive before the write completes:
  memcpy(m_sendBuffer.data(), m_writeBuffer.data(), length);
  m_writeBufferOffset -= length;
  if(m_writeBufferOffset > 0)
  {
    memmove(m_writeBuffer.data(), m_writeBuffer.data() + length, m_writeBufferOffset);
  }

  m_waitingForResponse = true;
  m_responseTimer.expires_after(responseTimeout);
  m_responseTimer.async_wait(
    [this, sendCount=++m_sendCount](const boost::system::error_code& ec)
    {
      if(!ec && m_waitingForResponse && sendCount == m_sendCount)
      {
        m_waitingForResponse = false;
        write();
      }
    });

  boost::asio::async_write(m_socket, boost::asio::buffer(m_sendBuffer.data(), length),
    [this](const boost::system::error_code& ec, std::size_t /*bytesTransferred*/)
    {
      if(ec && ec != boost::asio::error::operation_aborted)
      {
        EventLoop::call(
          [this, ec]()
          {
            Log::log(m_kernel.logId, LogMessage::E2007_SOCKET_WRITE_FAILED_X, ec);
            m_kernel.error();
          });
      }
    });
}

void TCPIOHandler::commandResponseReceived()
{
  if(m_waitingForResponse)
  {
    m_responseTimer.cancel();
    m_waitingForResponse = false;
    write();
  }
}

}
