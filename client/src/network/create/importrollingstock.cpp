/**
 * client/src/network/create/importrollingstock.cpp
 *
 * This file is part of the traintastic source code.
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

#include "importrollingstock.hpp"
#include "setobjectproperties.hpp"
#include "../connection.hpp"
#include "../error.hpp"
#include "../method.hpp"
#include "../object.hpp"
#include "../objectproperty.hpp"
#include "../unitproperty.hpp"
#include <traintastic/locale/locale.hpp>

ImportRollingStock::ImportRollingStock(ObjectPtr world, RollingStock stock, QObject* parent)
  : QObject(parent)
  , m_world{std::move(world)}
  , m_stock{std::move(stock)}
  , m_requestId{Connection::invalidRequestId}
{
}

ImportRollingStock::~ImportRollingStock()
{
  m_setPropertiesWatcher.reset(); // before its lambda's this is gone
  if(m_setProperties)
  {
    m_setProperties->cancel();
  }
  if(m_requestId != Connection::invalidRequestId)
  {
    m_world->connection()->cancelRequest(m_requestId);
  }
}

void ImportRollingStock::start()
{
  auto* property = m_world->getObjectProperty("rail_vehicles");
  if(!property)
  {
    m_errors.append(QStringLiteral("The world has no rail vehicle list"));
    finish();
    return;
  }
  m_requestId = property->getObject(
    [this](const ObjectPtr& list, std::optional<const Error> error)
    {
      m_requestId = Connection::invalidRequestId;
      if(!list)
      {
        m_errors.append(error ? error->toString() : QStringLiteral("Can't get the rail vehicle list"));
        finish();
        return;
      }
      m_vehicleList = list;

      // the server enables "create" only in edit mode:
      const auto* create = m_vehicleList->getMethod("create");
      if(!create || !create->getAttributeBool(AttributeName::Enabled, true))
      {
        m_errors.append(Locale::tr("qtapp.import_rolling_stock:edit_mode_required"));
        finish();
        return;
      }
      getTrainList();
    });
}

void ImportRollingStock::getTrainList()
{
  auto* property = m_world->getObjectProperty("trains");
  if(!property)
  {
    m_errors.append(QStringLiteral("The world has no train list"));
    finish();
    return;
  }
  m_requestId = property->getObject(
    [this](const ObjectPtr& list, std::optional<const Error> error)
    {
      m_requestId = Connection::invalidRequestId;
      if(!list)
      {
        m_errors.append(error ? error->toString() : QStringLiteral("Can't get the train list"));
        finish();
        return;
      }
      m_trainList = list;
      m_index = 0;
      createNextVehicle();
    });
}

void ImportRollingStock::createNextVehicle()
{
  if(m_index >= m_stock.vehicles.size())
  {
    m_index = 0;
    createNextTrain();
    return;
  }

  const auto& vehicle = m_stock.vehicles[m_index];
  auto* create = m_vehicleList->getMethod("create");
  m_requestId = create->call(vehicle.classId,
    [this](const ObjectPtr& object, std::optional<const Error> error)
    {
      m_requestId = Connection::invalidRequestId;
      const auto& spec = m_stock.vehicles[m_index];
      if(!object)
      {
        m_errors.append(QStringLiteral("%1 (%2): %3").arg(spec.name, spec.classId, error ? error->toString() : QStringLiteral("not created")));
        m_index++;
        createNextVehicle();
        return;
      }
      m_current = object;
      m_vehiclesCreated++;
      if(!spec.ref.isEmpty())
      {
        m_vehicleIds[spec.ref] = object->getPropertyValueString("id");
      }
      setUpVehicle(spec);
    });
}

void ImportRollingStock::setUpVehicle(const RollingStock::Vehicle& vehicle)
{
  if(!vehicle.name.isEmpty())
  {
    m_current->setPropertyValue("name", QVariant(vehicle.name));
  }

  // set the unit first, then the value in that unit:
  const auto setQuantity =
    [this](const QString& name, const auto& quantity)
    {
      if(!quantity)
      {
        return;
      }
      if(auto* property = m_current->getUnitProperty(name))
      {
        property->setUnitValue(static_cast<qint64>(quantity->unit));
        property->setValueVariant(QVariant(quantity->value));
      }
    };
  setQuantity(QStringLiteral("length"), vehicle.length);
  setQuantity(QStringLiteral("speed_max"), vehicle.speedMax);
  setQuantity(QStringLiteral("weight"), vehicle.weight);

  const auto next =
    [this]()
    {
      m_current.reset();
      m_index++;
      createNextVehicle();
    };

  if(!vehicle.decoder)
  {
    next();
    return;
  }

  // the server creates a decoder with powered vehicles only:
  if(auto* decoder = m_current->getObjectProperty("decoder"); !decoder || !decoder->hasObject())
  {
    m_errors.append(QStringLiteral("%1 (%2): has no decoder, decoder ignored").arg(vehicle.name, vehicle.classId));
    next();
    return;
  }

  // the protocol before the address: the address range depends on it
  Properties properties;
  properties.emplace_back(QStringLiteral("decoder.protocol"), QVariant(static_cast<int>(vehicle.decoder->protocol)));
  properties.emplace_back(QStringLiteral("decoder.address"), QVariant(static_cast<int>(vehicle.decoder->address)));
  m_setProperties = std::make_shared<SetObjectProperties>(m_current, std::move(properties));
  if(m_setProperties->future().isFinished())
  {
    next();
    return;
  }
  m_setPropertiesWatcher = std::make_unique<QFutureWatcher<ObjectPtr>>();
  connect(m_setPropertiesWatcher.get(), &QFutureWatcher<ObjectPtr>::finished, this, next);
  m_setPropertiesWatcher->setFuture(m_setProperties->future());
}

void ImportRollingStock::createNextTrain()
{
  if(m_index >= m_stock.trains.size())
  {
    finish();
    return;
  }

  auto* create = m_trainList->getMethod("create");
  m_requestId = create->call(
    [this](const ObjectPtr& object, std::optional<const Error> error)
    {
      m_requestId = Connection::invalidRequestId;
      const auto& spec = m_stock.trains[m_index];
      if(!object)
      {
        m_errors.append(QStringLiteral("%1: %2").arg(spec.name, error ? error->toString() : QStringLiteral("not created")));
        m_index++;
        createNextTrain();
        return;
      }
      m_current = object;
      m_trainsCreated++;
      if(!spec.name.isEmpty())
      {
        m_current->setPropertyValue("name", QVariant(spec.name));
      }

      auto* vehicles = m_current->getObjectProperty("vehicles");
      if(!vehicles || spec.vehicles.isEmpty())
      {
        m_current.reset();
        m_index++;
        createNextTrain();
        return;
      }
      m_requestId = vehicles->getObject(
        [this](const ObjectPtr& list, std::optional<const Error> listError)
        {
          m_requestId = Connection::invalidRequestId;
          const auto& train = m_stock.trains[m_index];
          if(auto* add = list ? list->getMethod("add") : nullptr)
          {
            for(const auto& ref : train.vehicles)
            {
              if(auto it = m_vehicleIds.find(ref); it != m_vehicleIds.end())
              {
                add->call(it->second);
              }
              else
              {
                m_errors.append(QStringLiteral("%1: vehicle \"%2\" wasn't created").arg(train.name, ref));
              }
            }
          }
          else
          {
            m_errors.append(QStringLiteral("%1: %2").arg(train.name, listError ? listError->toString() : QStringLiteral("can't add vehicles")));
          }
          m_current.reset();
          m_index++;
          createNextTrain();
        });
    });
}

void ImportRollingStock::finish()
{
  m_current.reset();
  emit finished(m_vehiclesCreated, m_trainsCreated, m_errors);
}
