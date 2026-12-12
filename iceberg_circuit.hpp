#pragma once

namespace iceworld {
// Two transit tokens feed the two contacts on each district's shutter.
// These rooms never enter the generated campaign or its saved route tables.
inline EngineGrid build_circuit(int district) {
  EngineGrid g(54,62);
  const auto &stop=iceberg::DebugTour[iceberg::CircuitStart+district];
  g.adventure_level=true;
  g.template_id=stop.room;
  g.room_name=stop.title;
  g.district=district;
  g.room_role=iceberg::RoomRole::Traverse;
  g.spawn_x=stop.entry_x;
  g.spawn_y=stop.entry_floor-kPlayerHeight;
  g.checkpoint_points={{g.spawn_x,g.spawn_y}};
  auto pier=[&](int x,int top,int width){g.add_solid_rect(x,top,width,62-top);};
  int floor=48;
  switch(district) {
    case 0: // A long berth with no ferry. Carry the speed of the approach.
      pier(0,48,18);pier(32,48,22);
      g.sweets={{13,47},{25,44}};
      break;
    case 1: // The return stroke puts the cylinder level with the boiler walk.
      pier(0,48,13);
      g.platforms.push_back({.base={13,47,7,.5},.dy=1,.period=5,.phase=.5,.pressure_piston=true});
      pier(24,40,9);pier(38,40,16);
      g.sweets={{16,46},{21,39}};
      floor=40;
      break;
    case 2: // Drop onto the awning to rebound to the upper tenement.
      pier(0,45,13);pier(13,50,12);pier(25,42,10);pier(41,42,13);
      g.springs.emplace_back(15,49.5,8,.6,13.,-34.,true);
      g.sweets={{18,49},{26,41}};
      floor=42;
      break;
    case 3: // Break the reading gallery and take the sorting belt below.
      pier(0,41,12);pier(12,48,17);pier(41,48,13);
      g.platforms.push_back({.base={12,41,9,.5},.fragile=true});
      g.sorting_belts.push_back({19,48,10,7.});
      g.sweets={{16,40},{17,47}};
      break;
    case 4: // Catch at the left turn, pass under the trellis and vault out.
      pier(0,48,14);pier(32,44,22);
      g.vines.push_back({21,36,11,-3.0});
      g.sweets={{21,47},{30,41}};
      floor=44;
      break;
    case 5: // Change from a cable car to a crumbling cornice.
      pier(0,48,12);pier(39,42,15);
      g.tows.push_back({12,44,27,38,5.});
      g.platforms.push_back({.base={28,42,6,.5},.fragile=true,.rime_shelf=true});
      g.sweets={{20,42},{31,41}};
      floor=42;
      break;
  }
  g.add_hazard_rect(0,56,54);
  g.goal={47.,floor-4.,3.,4.};
  g.goal_requires=3;
  g.gates.push_back({{44.,floor-6.,1.,6.},g.goal_requires});
  g.route_points={{g.spawn_x,stop.entry_floor},{42.,double(floor)},{48.,double(floor)}};
  return g;
}
}
