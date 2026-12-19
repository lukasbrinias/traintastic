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

#ifndef TRAINTASTIC_CLIENT_WIDGET_INTERFACECONNECTWIDGET_HPP
#define TRAINTASTIC_CLIENT_WIDGET_INTERFACECONNECTWIDGET_HPP

#include <QWidget>
#include <memory>
#include "../network/objectptr.hpp"

class QLabel;
class QPushButton;
class QTableView;
class QSortFilterProxyModel;
class Property;
class ServerLogTableModel;

//! Connect/disconnect button for an interface, with its state and its latest log messages.
class InterfaceConnectWidget : public QWidget
{
  private:
    static constexpr int logLines = 10;

    Property& m_online;
    ObjectPtr m_status;
    int m_statusRequestId;
    std::shared_ptr<ServerLogTableModel> m_log;
    QPushButton* m_button;
    QLabel* m_state;
    QSortFilterProxyModel* m_logFilter;
    QTableView* m_logView;

    void updateButton();
    void updateState();

  public:
    InterfaceConnectWidget(const ObjectPtr& interface, Property& online, QWidget* parent = nullptr);
    ~InterfaceConnectWidget() override;
};

#endif
