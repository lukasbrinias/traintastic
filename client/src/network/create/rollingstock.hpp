/**
 * client/src/network/create/rollingstock.hpp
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

#ifndef TRAINTASTIC_CLIENT_NETWORK_CREATE_ROLLINGSTOCK_HPP
#define TRAINTASTIC_CLIENT_NETWORK_CREATE_ROLLINGSTOCK_HPP

#include <optional>
#include <vector>
#include <QString>
#include <QStringList>
#include <traintastic/enum/decoderprotocol.hpp>
#include <traintastic/enum/lengthunit.hpp>
#include <traintastic/enum/speedunit.hpp>
#include <traintastic/enum/weightunit.hpp>

class QByteArray;

/**
 * \brief Rolling stock read from a JSON file, for import into a world
 *
 * \code{.json}
 * {
 *   "format": "traintastic-rolling-stock",
 *   "version": 1,
 *   "vehicles": [
 *     {
 *       "ref": "br89",
 *       "type": "locomotive",
 *       "name": "BR 89",
 *       "decoder": { "protocol": "dcc_long", "address": 1013 },
 *       "length": { "value": 9.6, "unit": "m" },
 *       "speed_max": { "value": 45, "unit": "kmph" },
 *       "weight": { "value": 48, "unit": "ton" }
 *     }
 *   ],
 *   "trains": [
 *     { "name": "Local train", "vehicles": ["br89"] }
 *   ]
 * }
 * \endcode
 *
 * "type" is the last part of a rail vehicle class id (locomotive,
 * multiple_unit, freight_wagon, tank_wagon, ...). "ref" names a vehicle inside
 * the file only, for the trains to refer to. Everything but "type" is
 * optional; units are those of the world file (m, cm, mm, yd, ft, in; mps,
 * kmph, mph; kg, ton, short_tons, long_tons).
 */
struct RollingStock
{
  template<class Unit>
  struct Quantity
  {
    double value;
    Unit unit;
  };

  struct Decoder
  {
    DecoderProtocol protocol;
    uint16_t address;
  };

  struct Vehicle
  {
    QString ref;
    QString classId;
    QString name;
    std::optional<Decoder> decoder;
    std::optional<Quantity<LengthUnit>> length;
    std::optional<Quantity<SpeedUnit>> speedMax;
    std::optional<Quantity<WeightUnit>> weight;
  };

  struct Train
  {
    QString name;
    QStringList vehicles; //!< refs
  };

  std::vector<Vehicle> vehicles;
  std::vector<Train> trains;
};

/**
 * \brief Parse a rolling stock JSON file
 *
 * \param[in] json File contents
 * \param[out] errors One line per problem; an entry with an error is skipped
 * \return What could be read, empty if the file isn't rolling stock JSON
 */
RollingStock parseRollingStock(const QByteArray& json, QStringList& errors);

#endif
