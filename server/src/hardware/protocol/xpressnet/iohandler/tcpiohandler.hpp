/**
 * server/src/hardware/protocol/xpressnet/iohandler/tcpiohandler.hpp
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

#ifndef TRAINTASTIC_SERVER_HARDWARE_PROTOCOL_XPRESSNET_IOHANDLER_TCPIOHANDLER_HPP
#define TRAINTASTIC_SERVER_HARDWARE_PROTOCOL_XPRESSNET_IOHANDLER_TCPIOHANDLER_HPP

#include "hardwareiohandler.hpp"
#include <chrono>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/steady_timer.hpp>

namespace XpressNet {

class TCPIOHandler final : public HardwareIOHandler
{
  private:
    static constexpr auto responseTimeout = std::chrono::seconds(5);

    const std::string m_hostname;
    const uint16_t m_port;
    boost::asio::ip::tcp::socket m_socket;
    boost::asio::ip::tcp::endpoint m_endpoint;
    boost::asio::steady_timer m_responseTimer;
    std::array<std::byte, 32> m_sendBuffer;
    uint32_t m_sendCount = 0;
    bool m_connected = false;
    bool m_waitingForResponse = false;

    void read();
    void write() final;
    void commandResponseReceived() final;

  public:
    TCPIOHandler(Kernel& kernel, std::string hostname, uint16_t port);
    ~TCPIOHandler() final;

    void start() final;
    void stop() final;
};

}

#endif

