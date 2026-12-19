/**
 * client/src/network/create/rollingstock.cpp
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

#include "rollingstock.hpp"
#include <set>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

constexpr int formatVersion = 1;

template<class T>
std::optional<T> enumFromString(const QString& name)
{
  for(const auto& it : EnumValues<T>::value)
  {
    if(name == QLatin1String(it.second))
    {
      return it.first;
    }
  }
  return std::nullopt;
}

template<class Unit>
std::optional<RollingStock::Quantity<Unit>> readQuantity(const QJsonObject& vehicle, const QString& key, const QString& where, QStringList& errors, bool& ok)
{
  if(!vehicle.contains(key))
  {
    return std::nullopt;
  }
  const QJsonObject object = vehicle[key].toObject();
  const auto unit = enumFromString<Unit>(object["unit"].toString());
  if(!object["value"].isDouble() || !unit)
  {
    errors.append(QStringLiteral("%1: \"%2\" needs a number \"value\" and a known \"unit\"").arg(where, key));
    ok = false;
    return std::nullopt;
  }
  return RollingStock::Quantity<Unit>{object["value"].toDouble(), *unit};
}

}

RollingStock parseRollingStock(const QByteArray& json, QStringList& errors)
{
  RollingStock stock;

  QJsonParseError parseError;
  const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
  if(parseError.error != QJsonParseError::NoError)
  {
    errors.append(QStringLiteral("Not valid JSON: %1 (offset %2)").arg(parseError.errorString()).arg(parseError.offset));
    return stock;
  }
  const QJsonObject root = doc.object();
  if(root["format"].toString() != QLatin1String("traintastic-rolling-stock"))
  {
    errors.append(QStringLiteral("Not a rolling stock file: \"format\" must be \"traintastic-rolling-stock\""));
    return stock;
  }
  if(root["version"].toInt() != formatVersion)
  {
    errors.append(QStringLiteral("Unsupported version %1, expected %2").arg(root["version"].toInt()).arg(formatVersion));
    return stock;
  }

  std::set<QString> refs;
  const QJsonArray vehicles = root["vehicles"].toArray();
  for(qsizetype i = 0; i < vehicles.size(); i++)
  {
    const QJsonObject object = vehicles[i].toObject();
    const QString where = QStringLiteral("Vehicle %1").arg(i + 1);
    bool ok = true;

    RollingStock::Vehicle vehicle;
    vehicle.ref = object["ref"].toString();
    vehicle.name = object["name"].toString();

    const QString type = object["type"].toString();
    if(type.isEmpty())
    {
      errors.append(QStringLiteral("%1: \"type\" is missing").arg(where));
      ok = false;
    }
    vehicle.classId = QStringLiteral("vehicle.rail.") + type;

    bool refInserted = false;
    if(!vehicle.ref.isEmpty())
    {
      refInserted = refs.insert(vehicle.ref).second;
      if(!refInserted)
      {
        errors.append(QStringLiteral("%1: \"ref\" \"%2\" is used twice").arg(where, vehicle.ref));
        ok = false;
      }
    }

    if(object.contains("decoder"))
    {
      const QJsonObject decoder = object["decoder"].toObject();
      const auto protocol = enumFromString<DecoderProtocol>(decoder["protocol"].toString());
      const int address = decoder["address"].toInt(-1);
      if(!protocol || address < 0 || address > 0xFFFF)
      {
        errors.append(QStringLiteral("%1: \"decoder\" needs a known \"protocol\" and an \"address\"").arg(where));
        ok = false;
      }
      else
      {
        vehicle.decoder = RollingStock::Decoder{*protocol, static_cast<uint16_t>(address)};
      }
    }

    vehicle.length = readQuantity<LengthUnit>(object, QStringLiteral("length"), where, errors, ok);
    vehicle.speedMax = readQuantity<SpeedUnit>(object, QStringLiteral("speed_max"), where, errors, ok);
    vehicle.weight = readQuantity<WeightUnit>(object, QStringLiteral("weight"), where, errors, ok);

    if(ok)
    {
      stock.vehicles.push_back(std::move(vehicle));
    }
    else if(refInserted)
    {
      refs.erase(vehicle.ref); // trains referring to it get an error below
    }
  }

  const QJsonArray trains = root["trains"].toArray();
  for(qsizetype i = 0; i < trains.size(); i++)
  {
    const QJsonObject object = trains[i].toObject();
    const QString where = QStringLiteral("Train %1").arg(i + 1);
    bool ok = true;

    RollingStock::Train train;
    train.name = object["name"].toString();
    for(const auto& value : object["vehicles"].toArray())
    {
      const QString ref = value.toString();
      if(!refs.count(ref))
      {
        errors.append(QStringLiteral("%1: no importable vehicle with \"ref\" \"%2\"").arg(where, ref));
        ok = false;
      }
      train.vehicles.append(ref);
    }

    if(ok)
    {
      stock.trains.push_back(std::move(train));
    }
  }

  return stock;
}
