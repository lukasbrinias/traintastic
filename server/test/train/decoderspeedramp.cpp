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

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include "../src/core/eventloop.hpp"
#include "../src/world/world.hpp"
#include "../src/world/worldloader.hpp"
#include "../src/world/worldsaver.hpp"
#include "../src/core/method.tpp"
#include "../src/core/objectproperty.tpp"
#include "../src/train/train.hpp"
#include "../src/train/trainlist.hpp"

namespace {

std::filesystem::path saveWorld(const World& world)
{
  const auto path = std::filesystem::temp_directory_path() / std::string(world.uuid.value());
  WorldSaver saver(world, path, WorldSaver::Options{.isAutoSave = false, .isExport = false});
  return path;
}

std::shared_ptr<Train> loadFirstTrain(const std::filesystem::path& path, std::shared_ptr<World>& world)
{
  WorldLoader loader(path);
  world = loader.world();
  REQUIRE(world);
  REQUIRE(world->trains->length == 1);
  return world->trains->operator[](0);
}

}

TEST_CASE("Train: decoder speed ramp", "[train][train-decoder-speed-ramp]")
{
  EventLoop::reset();

  SECTION("new train uses the decoder's ramp")
  {
    auto world = World::create();
    auto train = world->trains->create();
    REQUIRE(train->decoderSpeedRamp.value());
    REQUIRE_FALSE(train->accelerationRate.getAttribute<bool>(AttributeName::Enabled));
    REQUIRE_FALSE(train->brakingRate.getAttribute<bool>(AttributeName::Enabled));

    train->decoderSpeedRamp = false;
    REQUIRE(train->accelerationRate.getAttribute<bool>(AttributeName::Enabled));
    REQUIRE(train->brakingRate.getAttribute<bool>(AttributeName::Enabled));
  }

  SECTION("setting survives save and load")
  {
    std::filesystem::path path;
    {
      auto world = World::create();
      auto train = world->trains->create();
      train->decoderSpeedRamp = false;
      path = saveWorld(*world);
    }
    std::shared_ptr<World> world;
    auto train = loadFirstTrain(path, world);
    REQUIRE_FALSE(train->decoderSpeedRamp.value());
    world.reset();
    std::filesystem::remove_all(path);
  }

  SECTION("train saved before the setting existed keeps Traintastic's ramp")
  {
    std::filesystem::path path;
    {
      auto world = World::create();
      world->trains->create();
      path = saveWorld(*world);
    }

    // remove the key, as in a world saved by an older version:
    const auto file = path / World::filename;
    nlohmann::json data;
    {
      std::ifstream in(file);
      data = nlohmann::json::parse(in);
    }
    size_t removed = 0;
    for(auto& object : data["objects"])
      if(object.value("class_id", "") == Train::classId)
        removed += object.erase("decoder_speed_ramp");
    REQUIRE(removed == 1);
    {
      std::ofstream out(file);
      out << data.dump(2);
    }

    std::shared_ptr<World> world;
    auto train = loadFirstTrain(path, world);
    REQUIRE_FALSE(train->decoderSpeedRamp.value());
    REQUIRE(train->accelerationRate.getAttribute<bool>(AttributeName::Enabled));
    world.reset();
    std::filesystem::remove_all(path);
  }
}
