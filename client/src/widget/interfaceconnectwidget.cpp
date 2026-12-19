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

#include "interfaceconnectwidget.hpp"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QVBoxLayout>
#include <traintastic/enum/interfacestate.hpp>
#include <traintastic/locale/locale.hpp>
#include "../network/connection.hpp"
#include "../network/error.hpp"
#include "../network/object.hpp"
#include "../network/objectproperty.hpp"
#include "../network/property.hpp"
#include "../network/serverlogtablemodel.hpp"

InterfaceConnectWidget::InterfaceConnectWidget(const ObjectPtr& interface, Property& online, QWidget* parent)
  : QWidget(parent)
  , m_online{online}
  , m_statusRequestId{Connection::invalidRequestId}
  , m_log{interface->connection()->serverLogTableModel()}
  , m_button{new QPushButton(this)}
  , m_state{new QLabel(this)}
  , m_logFilter{new QSortFilterProxyModel(this)}
  , m_logView{new QTableView(this)}
{
  // button and state:
  auto* top = new QHBoxLayout();
  top->setContentsMargins(0, 0, 0, 0);
  top->addWidget(m_button);
  top->addWidget(m_state, 1);

  connect(m_button, &QPushButton::clicked, this,
    [this]()
    {
      m_online.setValueBool(!m_online.toBool());
    });
  connect(&m_online, &Property::valueChangedBool, this, &InterfaceConnectWidget::updateButton);
  connect(&m_online, &Property::attributeChanged, this,
    [this](AttributeName name, const QVariant& value)
    {
      if(name == AttributeName::Enabled)
      {
        m_button->setEnabled(value.toBool());
      }
    });
  m_button->setEnabled(m_online.getAttributeBool(AttributeName::Enabled, true));

  if(auto* status = interface->getObjectProperty("status"); status && status->hasObject())
  {
    m_statusRequestId = interface->connection()->getObject(*status,
      [this](const ObjectPtr& object, std::optional<const Error> /*error*/)
      {
        m_statusRequestId = Connection::invalidRequestId;
        m_status = object;
        if(m_status)
        {
          if(auto* state = m_status->getProperty("state"))
          {
            connect(state, &AbstractProperty::valueChanged, this, &InterfaceConnectWidget::updateState);
          }
        }
        updateState();
      });
  }

  // the interface's latest log messages:
  m_logFilter->setSourceModel(m_log.get());
  m_logFilter->setFilterKeyColumn(ServerLogTableModel::columnObject);
  m_logFilter->setFilterFixedString(interface->getPropertyValueString("id"));

  m_logView->setModel(m_logFilter);
  m_logView->setColumnHidden(ServerLogTableModel::columnObject, true);
  m_logView->setColumnHidden(ServerLogTableModel::columnCode, true);
  m_logView->setWordWrap(false);
  m_logView->setSelectionMode(QAbstractItemView::NoSelection);
  m_logView->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_logView->horizontalHeader()->hide();
  m_logView->horizontalHeader()->setStretchLastSection(true);
  m_logView->verticalHeader()->hide();
  m_logView->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
  m_logView->verticalHeader()->setDefaultSectionSize(fontMetrics().height() + 1);
  m_logView->setColumnWidth(ServerLogTableModel::columnTime, fontMetrics().averageCharWidth() * 28);
  m_logView->setFixedHeight(logLines * (fontMetrics().height() + 1) + 2 * m_logView->frameWidth());
  m_logView->scrollToBottom();
  connect(m_log.get(), &ServerLogTableModel::rowCountChanged, m_logView, &QTableView::scrollToBottom);

  auto* l = new QVBoxLayout();
  l->setContentsMargins(0, 0, 0, 0);
  l->addLayout(top);
  l->addWidget(m_logView);
  setLayout(l);

  updateButton();
  updateState();
}

InterfaceConnectWidget::~InterfaceConnectWidget()
{
  if(m_statusRequestId != Connection::invalidRequestId)
  {
    m_online.object().connection()->cancelRequest(m_statusRequestId);
  }
}

void InterfaceConnectWidget::updateButton()
{
  m_button->setText(Locale::tr(m_online.toBool() ? "qtapp.interface:disconnect" : "qtapp.interface:connect"));
}

void InterfaceConnectWidget::updateState()
{
  QString text;
  if(m_status)
  {
    if(auto* property = m_status->getProperty("state"))
    {
      const auto state = property->toEnum<InterfaceState>();
      if(EnumValues<InterfaceState>::value.count(state) != 0)
      {
        text = Locale::tr(QString(EnumName<InterfaceState>::value).append(":").append(EnumValues<InterfaceState>::value.at(state)));
      }
    }
  }
  m_state->setText(text);
}
