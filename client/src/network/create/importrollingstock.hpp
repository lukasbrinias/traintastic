/**
 * client/src/network/create/importrollingstock.hpp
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

#ifndef TRAINTASTIC_CLIENT_NETWORK_CREATE_IMPORTROLLINGSTOCK_HPP
#define TRAINTASTIC_CLIENT_NETWORK_CREATE_IMPORTROLLINGSTOCK_HPP

#include <map>
#include <memory>
#include <QObject>
#include <QFutureWatcher>
#include "rollingstock.hpp"
#include "../objectptr.hpp"

class SetObjectProperties;

/**
 * \brief Creates the vehicles and trains of a RollingStock in a world
 *
 * One object at a time: the vehicles first, then the trains, each train with
 * the vehicles it refers to. The world must be in edit mode.
 */
class ImportRollingStock : public QObject
{
  Q_OBJECT

  private:
    ObjectPtr m_world;
    RollingStock m_stock;
    ObjectPtr m_vehicleList;
    ObjectPtr m_trainList;
    ObjectPtr m_current; //!< object being set up, kept alive until done
    std::map<QString, QString> m_vehicleIds; //!< ref -> object id
    size_t m_index = 0;
    int m_requestId;
    std::shared_ptr<SetObjectProperties> m_setProperties;
    std::unique_ptr<QFutureWatcher<ObjectPtr>> m_setPropertiesWatcher;
    int m_vehiclesCreated = 0;
    int m_trainsCreated = 0;
    QStringList m_errors;

    void getTrainList();
    void createNextVehicle();
    void setUpVehicle(const RollingStock::Vehicle& vehicle);
    void createNextTrain();
    void finish();

  public:
    ImportRollingStock(ObjectPtr world, RollingStock stock, QObject* parent = nullptr);
    ~ImportRollingStock() override;

    void start();

  signals:
    void finished(int vehiclesCreated, int trainsCreated, const QStringList& errors);
};

#endif
