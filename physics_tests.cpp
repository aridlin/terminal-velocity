#define TERMINAL_VELOCITY_NO_TUI_MAIN
#include "main.cpp"
#include <fstream>
#include <stdexcept>
void check(bool ok, const char *what) {
  if (!ok)
    throw std::runtime_error(what);
  std::cout << "PASS " << what << '\n';
}
EngineGrid flat() {
  EngineGrid g(200, 60);
  g.add_solid_rect(0, 40, 200, 20);
  g.spawn_x = 5;
  g.spawn_y = 40 - kPlayerHeight;
  g.goal = {190, 30, 3, 10};
  return g;
}
void ticks(GameState &s, const EngineGrid &g, Controls c, int n) {
  for (int i = 0; i < n; ++i) {
    update_step(s, g, c, 1. / 120);
    c.jump_pressed = c.dash_pressed = c.restart = false;
  }
}
double jump_height(bool held) {
  auto g = flat();
  auto s = new_state(g);
  ticks(s, g, {}, 2);
  double base = s.player.y, miny = base;
  Controls c;
  c.jump_pressed = true;
  c.jump_held = held;
  for (int i = 0; i < 150; ++i) {
    ticks(s, g, c, 1);
    c.jump_pressed = false;
    miny = std::min(miny, s.player.y);
  }
  return base - miny;
}
GameState replay(int hz) {
  auto g = flat();
  auto s = new_state(g);
  FixedStepper step;
  Controls c;
  c.move = 1;
  for (int i = 0; i < hz * 3; ++i) {
    c.jump_pressed = i == hz;
    c.jump_held = i >= hz && i < hz * 2;
    step.advance(s, g, c, 1. / hz);
  }
  return s;
}
void test_slide() {
  auto g=flat();g.adventure_level=true;
  for(int dir:{-1,1}) {
    auto s=new_state(g);s.player.x=90;
    Controls run;run.move=dir;
    ticks(s,g,run,45);
    Controls down=run;down.fast_fall=true;
    auto chain=s;
    Controls dash=run;dash.dash_pressed=true;
    ticks(chain,g,dash,17);ticks(chain,g,down,1);ticks(chain,g,run,6);
    check(chain.player.slide_left>0. && chain.player.grounded && chain.player.vx*dir>22.,
          "Down near the end of a ground dash banks speed into a slide");
    auto launch=run;launch.jump_pressed=launch.jump_held=true;
    ticks(chain,g,launch,12);
    check(chain.player.vx*dir>22.&&!chain.player.grounded,"dash to slide to jump preserves banked speed");
    auto off=s;off.player.y-=8;off.player.grounded=false;
    ticks(off,g,dash,17);ticks(off,g,down,1);ticks(off,g,run,6);
    check(!off.player.grounded&&off.player.slide_left==0.,"no phantom slide on an air dash");
    auto reference=s;reference.reference_movement=true;
    ticks(reference,g,down,1);
    check(reference.player.slide_left==0.,"reference route keeps its original acceleration");
    auto held=s;
    ticks(held,g,down,90);
    check(held.player.slide_left==0.,"holding Down cannot retrigger the slide");
    FixedStepper input;
    auto tap=run;tap.fast_fall_pressed=true;
    input.advance(s,g,tap,.001);input.advance(s,g,run,1./120);
    check(s.player.slide_left>0. && s.player.vx*dir>16.,"a short Down tap at running speed starts a slide");
    auto stop=s;Controls brake;brake.move=-dir;
    ticks(stop,g,brake,1);
    check(stop.player.slide_left==0.&&stop.player.vx*dir<s.player.vx*dir,"steering back brakes immediately");
    ticks(s,g,run,7);
    auto jump=run;jump.jump_held=jump.jump_pressed=true;
    const auto speed=s.player.vx;
    ticks(s,g,jump,18);
    check(!s.player.grounded&&s.player.slide_left==0.&&s.player.vx==speed&&speed*dir>15.&&s.player.can_dash(),
          "a slide jump carries speed without spending a dash");
    Controls retry;retry.restart=true;
    ticks(s,g,retry,1);
    check(s.player.slide_cooldown==0.&&!s.player.down_held,"retry clears slide state");
    auto air=new_state(g);air.player.x=90;air.player.y-=1;air.player.vx=dir*kMaxRunSpeed;air.player.grounded=false;
    ticks(air,g,down,26);
    check(air.player.grounded&&air.player.slide_left==0.,"fast fall alone never initiates a slide on landing");
  }
}

int main() {
  try {
    test_slide();
    auto g = flat();
    auto s = new_state(g);
    ticks(s, g, {}, 120);
    check(s.player.grounded &&
              std::abs(s.player.y - (40 - kPlayerHeight)) < 1e-6,
          "stable resting contact");
    {
      auto rally=flat();
      rally.adventure_level=true;
      const double x=rally.spawn_x,y=rally.spawn_y;
      rally.sweets={{x-.87,y+.8},{x-.94,y+.8},{x+kPlayerWidth+.87,y+.8},
                   {x+kPlayerWidth+.94,y+.8},{x+.45,y-1.14},{x+.45,y-1.26}};
      auto runner=new_state(rally);
      FixedStepper step;
      step.advance(runner,rally,{},1./120);
      // An edge of the silhouette counts. A token outside the courier does not.
      check(runner.collected[0]&&runner.collected[1]&&runner.collected[2]&&
            runner.collected[3]&&runner.collected[4]&&!runner.collected[5],
            "token pickup reaches both sides and the top of the drawn sprite");
      rally.sweets={{x-1.06,y+.8},{x+kPlayerWidth+1.06,y+.8}};
      runner=new_state(rally);
      step.advance(runner,rally,{},1./120);
      check(runner.sweets_count()==0,"a near miss outside the token hitbox stays uncollected");
    }
    Controls c;
    c.move = 1;
    ticks(s, g, c, 120);
    check(std::abs(s.player.vx - kMaxRunSpeed) < 1e-8,
          "run speed reaches target");
    ticks(s, g, {}, 30);
    check(std::abs(s.player.vx) < 1e-8, "release stops ground motion");
    double full = jump_height(true), shortjump = jump_height(false);
    check(full > 4 && full < 5 && shortjump < full * .75,
          "variable jump height");
    std::cout << "jump full=" << full << " short=" << shortjump << '\n';
    auto a = replay(30), b = replay(60), d = replay(144);
    check(std::abs(a.player.x - b.player.x) < 1e-7 &&
              std::abs(a.player.x - d.player.x) < 1e-7 &&
              std::abs(a.player.y - d.player.y) < 1e-7,
          "identical physics at 30 / 60 / 144 Hz");
    s = new_state(g);
    ticks(s, g, {}, 1);
    FixedStepper step;
    c = {};
    c.jump_pressed = true;
    step.advance(s, g, c, .001);
    c.jump_pressed = false;
    step.advance(s, g, c, .009);
    check(s.player.vy < 0, "short tap retained between ticks");
    s = new_state(g);
    s.player.y = 20;
    s.player.vx = 8;
    c = {};
    c.dash_pressed = true;
    c.move = 1;
    c.aim_y = -1;
    ticks(s, g, c, 1);
    check(std::abs(std::hypot(s.player.vx, s.player.vy) - kDashSpeed) < 1e-6,
          "diagonal dash normalized");
    c.dash_pressed = false;
    ticks(s, g, c, 26);
    check(!s.player.dash_available, "air dash cannot recharge in midair");
    auto adventure = flat();
    adventure.adventure_level = true;
    {
      auto player=new_state(adventure);
      player.player.y=20.;
      FixedStepper input_frames;
      input_frames.advance(player,adventure,{.move=-1,.dash_pressed=true,.aim_y=-1},.004);
      check(player.player.dash_time_left==0.,"a short input poll waits for the next physics tick");
      input_frames.advance(player,adventure,{.move=1},.005);
      check(player.player.vx<-20.&&player.player.vy<-20.,
        "a dash keeps the aim on its press when steering changes before the next tick");
      player=new_state(adventure);
      player.player.y=20.;
      input_frames={};
      input_frames.advance(player,adventure,{.dash_pressed=true,.aim_y=-1},.002);
      input_frames.advance(player,adventure,{.move=1,.dash_pressed=true},.002);
      input_frames.advance(player,adventure,{.move=-1},.005);
      check(player.player.vx>20.&&std::abs(player.player.vy)<1e-8,
        "a second press before the tick replaces the queued dash aim");
      player=new_state(adventure);
      player.player.y=20.;
      player.player.facing=-1;
      input_frames={};
      input_frames.advance(player,adventure,{.dash_pressed=true},.004);
      input_frames.advance(player,adventure,{.move=1},.005);
      check(player.player.vx<-20.&&std::abs(player.player.vy)<1e-8,
        "a neutral press keeps the facing direction when steering follows it");
      player=new_state(adventure);
      player.player.y=20.;
      input_frames={};
      input_frames.advance(player,adventure,{.move=1,.dash_pressed=true,.dash_pressed_direction=std::pair{0,-1}},1./120);
      check(std::abs(player.player.vx)<1e-8&&player.player.vy<-20.,
        "an explicit frontend dash direction takes priority over newer steering");
      player=new_state(g);
      player.player.y=20.;
      input_frames={};
      input_frames.advance(player,g,{.move=-1,.dash_pressed=true,.aim_y=-1},.004);
      input_frames.advance(player,g,{.move=1},.005);
      check(player.player.vx>20.&&std::abs(player.player.vy)<1e-8,
        "classic courses retain their reference input timing");
    }
    auto land_and_dash = [](const EngineGrid &floor) {
      auto state = new_state(floor);
      state.player.y = 40 - kPlayerHeight - .03;
      state.player.vy = 10;
      state.player.dash_available = false;
      world_step(state, floor, {}, 1./120);
      return state;
    };
    auto landed = land_and_dash(adventure);
    check(landed.player.grounded && !landed.player.can_dash(),
          "landing begins a short dash cooldown");
    Controls dash;
    dash.move = 1;
    dash.dash_pressed = true;
    for(int i=0;i<13;++i) {
      world_step(landed,adventure,dash,1./120);
      check(landed.player.dash_time_left==0.&&landed.player.dash_buffer_left==0.&&!landed.player.can_dash(),
        "pressing dash during recovery cannot queue or spend a charge");
    }
    world_step(landed,adventure,{},1./120);
    check(landed.player.can_dash()&&landed.player.dash_time_left==0.,
      "landing recovery restores the charge on tick 14 with no automatic dash");
    world_step(landed,adventure,dash,1./120);
    check(landed.player.dash_time_left>0.&&landed.player.vx>20.,
      "a fresh press spends a ready charge on the same tick");
    auto early=new_state(adventure);
    early.player.y=40-kPlayerHeight-.34;
    early.player.vy=10.;
    early.player.dash_available=false;
    Controls up;up.aim_y=-1;up.dash_pressed=true;
    world_step(early,adventure,up,1./120);
    check(!early.player.grounded&&early.player.dash_buffer_left>0.,
      "the midair dash buffer is available for midair refills");
    for(int i=0;i<19;++i)world_step(early,adventure,{},1./120);
    check(early.player.grounded&&early.player.can_dash()&&early.player.dash_time_left==0.,
      "touchdown discards an air dash queued before recovery");
    world_step(early,adventure,up,1./120);
    check(early.player.dash_time_left>0.&&std::abs(early.player.vx)<1e-6&&early.player.vy<-20.,
      "a ready upward dash launches with its aim on the press tick");
    check(land_and_dash(g).player.can_dash(), "classic courses retain their landing timing");
    Controls combo;
    combo.move = 1;
    combo.dash_pressed = combo.jump_pressed = true;
    auto step_combo = [&](const EngineGrid &course, Controls input, bool reference = false) {
      auto state = new_state(course);
      state.reference_movement = reference;
      ticks(state, course, {}, 2);
      world_step(state, course, input, 1./120);
      return state.player;
    };
    {
      constexpr double dt=1./120;
      auto finish_dash=[&](int direction,int wait,bool reference=false,bool airborne=false) {
        auto run=new_state(adventure);
        run.player.x=70;
        run.reference_movement=reference;
        ticks(run,adventure,{},2);
        if(airborne){run.player.y-=4;run.player.grounded=false;}
        for(int i=0;i<22+wait;++i)
          world_step(run,adventure,{.move=direction,.dash_pressed=i==0},dt);
        return run;
      };
      for(int side:{-1,1}) {
        const Controls takeoff{.move=side,.jump_held=true,.jump_pressed=true};
        double last=.43;
        for(int delay=0;delay<8;++delay) {
          auto run=finish_dash(side,delay);
          world_step(run,adventure,takeoff,dt);
          const auto &p=run.player;
          check(p.vx*side>20&&p.vy<-20&&p.dash_jump_left>0&&p.momentum_left>0&&
                p.momentum_left<last&&p.dash_link_left==0&&!p.can_dash(),
                "late forward takeoff carries progressively less speed without a free dash");
          last=p.momentum_left;
          world_step(run,adventure,takeoff,dt);
          check(p.vy>-kJumpSpeed+.8&&p.dash_jump_left<kDashJumpMarker,
                "a second press cannot jump again from the same landing");
        }
        auto expired=finish_dash(side,8),opposite=finish_dash(side,2),neutral=opposite;
        auto air=finish_dash(side,0,false,true),ref=finish_dash(side,1,true),retry=opposite;
        world_step(expired,adventure,takeoff,dt);
        world_step(opposite,adventure,{.move=-side,.jump_pressed=true},dt);
        world_step(neutral,adventure,{.jump_pressed=true},dt);
        world_step(air,adventure,takeoff,dt);
        world_step(ref,adventure,takeoff,dt);
        world_step(retry,adventure,{.restart=true},dt);
        check(expired.player.vy<0&&opposite.player.vy<0&&neutral.player.vy<0&&
              !expired.player.dash_jump_left&&!opposite.player.dash_jump_left&&!neutral.player.dash_jump_left,
              "expired, neutral and reverse inputs retain ordinary jumps");
        check(air.player.vy>=0&&!air.player.dash_jump_left&&!ref.player.dash_jump_left&&
              !retry.player.dash_link_left,"no airborne, reference or restart extension");
      }
    }
    auto buffered_combo=new_state(adventure);
    buffered_combo.player.y=38.-kPlayerHeight;
    world_step(buffered_combo,adventure,{.dash_pressed=true,.aim_y=1},1./120);
    for(int i=0;i<12&&!buffered_combo.player.grounded;++i)
      world_step(buffered_combo,adventure,{},1./120);
    check(buffered_combo.player.grounded&&buffered_combo.player.landing_dash_left>0&&
          buffered_combo.player.dash_time_left==0,
          "a downward dash ends at the floor and starts the landing cooldown");
    world_step(buffered_combo,adventure,combo,1./120);
    check(!buffered_combo.player.grounded&&buffered_combo.player.vy<0.&&
          buffered_combo.player.dash_time_left==0.&&buffered_combo.player.dash_jump_left==0.,
          "a Jump with an unavailable dash takes off immediately as an ordinary jump");
    for(int i=0;i<14;++i)world_step(buffered_combo,adventure,{},1./120);
    check(buffered_combo.player.dash_jump_left==0.&&buffered_combo.player.dash_time_left==0.,
          "the early chord cannot turn into a delayed dash jump");
    auto buffered_jump=land_and_dash(adventure);
    world_step(buffered_jump,adventure,{.jump_pressed=true},1./120);
    check(!buffered_jump.player.grounded&&buffered_jump.player.vy<0,
          "a jump without Dash still takes off during the landing cooldown");
    const auto launched = step_combo(adventure, combo);
    check(launched.dash_jump_left > 0 && launched.vx > 20 && launched.vy < 0,
          "same-tick Dash and Jump launch a grounded dash jump");
    combo.aim_y = -1;
    const auto diagonal_launch = step_combo(adventure, combo);
    check(diagonal_launch.dash_jump_left == 0 && diagonal_launch.dash_time_left > 0 && diagonal_launch.vy < 0,
          "aiming upward keeps a diagonal dash when Jump is pressed");
    combo.aim_y = 0;
    check(step_combo(g, combo).dash_jump_left == 0 && step_combo(adventure, combo, true).dash_jump_left == 0,
          "classic and reference movement retain same-tick launch behavior");
    {
      auto ice_floor=adventure;
      ice_floor.ice_strips.push_back({0,40,30,2});
      auto normal=new_state(ice_floor);
      normal.player.vx=8.;normal.player.grounded=true;
      auto boots=normal;
      boots.adventure.cosmetics=iceberg::DockBoots;
      auto trial=boots;
      trial.adventure.mode=iceberg::Mode::Trial;
      world_step(normal,ice_floor,{},1./120);
      world_step(boots,ice_floor,{},1./120);
      world_step(trial,ice_floor,{},1./120);
      check(boots.player.vx<normal.player.vx&&trial.player.vx==normal.player.vx,
        "Dock boots brake faster on ice and preserve trial physics");
      auto cells=adventure;cells.refills.push_back({6.65,30.8});
      auto short_reach=new_state(cells);
      short_reach.player.x=5.;short_reach.player.y=30.;short_reach.player.dash_available=false;
      auto satchel=short_reach;
      satchel.adventure.cosmetics=iceberg::SignalSatchel;
      auto trial_cell=satchel;trial_cell.adventure.mode=iceberg::Mode::Trial;
      world_step(short_reach,cells,{},1./120);
      world_step(satchel,cells,{},1./120);
      world_step(trial_cell,cells,{},1./120);
      check(!short_reach.player.dash_available&&satchel.player.dash_available&&!trial_cell.player.dash_available,
        "the Signal satchel reaches an extra dash cell without affecting trial distances");
    }
    auto lift = adventure;
    lift.platforms.push_back({{4,36,8,.5},0,.01,3,0});
    auto on_lift = new_state(lift);
    on_lift.player.y = 36 - kPlayerHeight - .02;
    on_lift.player.vy = 12;
    on_lift.player.dash_available = false;
    world_step(on_lift, lift, {}, 1./120);
    check(on_lift.player.support == 0 && !on_lift.player.can_dash(),
          "landing on a moving platform also starts the cooldown");
    for (int i = 0; i < 15; ++i) world_step(on_lift, lift, {}, 1./120);
    check(on_lift.player.support == 0 && on_lift.player.can_dash(), "the lift rider can dash after the cooldown");
    auto dropping = on_lift;
    FixedStepper drop_step;
    Controls quick_down;
    quick_down.fast_fall_pressed = true;
    drop_step.advance(dropping, lift, quick_down, .001);
    check(dropping.player.support == 0, "a short Down tap waits for the next physics step");
    drop_step.advance(dropping, lift, {}, 1./120);
    check(dropping.player.support == -1 && !dropping.player.grounded && dropping.player.drop_left > 0,
          "a short Down tap drops through a moving platform even after release");
    world_step(on_lift, lift, combo, 1./120);
    check(on_lift.player.dash_jump_left > 0 && on_lift.player.vy < 0,
          "same-tick dash jumps work off moving platforms");
    const auto ferry_room = iceworld::build_room(504,73,0);
    const auto &ferry = ferry_room.platforms.front();
    auto board = [&](double fraction) {
      auto rider = new_state(ferry_room);
      rider.elapsed=1.;
      const auto deck=ferry.at(rider.elapsed);
      rider.player.x=deck.x+deck.w*fraction;
      rider.player.y=deck.top()-kPlayerHeight-.02;
      rider.player.vy=10.;
      world_step(rider,ferry_room,{},1./120);
      return rider;
    };
    const Controls along_deck{.move=1,.dash_pressed=true};
    auto rider=board(.15);
    check(rider.player.support==0&&rider.player.can_dash(),"the courier boards the Harbor ferry");
    world_step(rider,ferry_room,along_deck,1./120);
    const double remaining=rider.player.dash_time_left;
    check(remaining>0.&&rider.player.support==0&&!rider.player.can_dash(),
          "a horizontal dash keeps ferry contact without recharging");
    auto followup=rider;
    world_step(followup,ferry_room,{},1./120);
    const Controls jump_after_dash{.move=1,.jump_held=true,.jump_pressed=true};
    world_step(followup,ferry_room,jump_after_dash,1./120);
    check(followup.player.dash_jump_left>0.&&followup.player.vy<0.&&
          followup.player.support<0&&!followup.player.can_dash(),
          "jumping during a horizontal ferry dash launches a dash jump");
    const double local_x=rider.player.x-ferry.at(rider.elapsed).x;
    world_step(rider,ferry_room,along_deck,1./120);
    check(rider.player.dash_time_left<remaining&&!rider.player.can_dash()&&
          std::abs(rider.player.x-ferry.at(rider.elapsed).x-local_x-kDashSpeed/120.)<1e-6,
          "a second input cannot restart the ferry dash and the deck still carries the courier");
    auto linked=rider;
    world_step(linked,ferry_room,jump_after_dash,1./120);
    check(linked.player.dash_jump_left>0&&!linked.player.can_dash()&&linked.player.support<0,
          "a ferry dash links into a forward jump without skipping recharge");
    for(int i=0;i<20;++i)world_step(rider,ferry_room,{},1./120);
    check(rider.player.support==0&&rider.player.grounded&&rider.player.landing_dash_left>0.,
          "finishing the dash on deck begins the ordinary landing cooldown");
    for(int i=0;i<20;++i)world_step(rider,ferry_room,{},1./120);
    check(rider.player.support==0&&rider.player.can_dash(),
          "the ferry restores the dash after the cooldown");
    auto off_deck=board(.9);
    world_step(off_deck,ferry_room,along_deck,1./120);
    for(int i=0;i<8;++i)world_step(off_deck,ferry_room,{},1./120);
    check(off_deck.player.support<0&&!off_deck.player.can_dash()&&off_deck.player.dash_time_left>0.,
          "dashing off the ferry crosses the edge and spends the dash");
    world_step(off_deck,ferry_room,jump_after_dash,1./120);
    check(off_deck.player.dash_jump_left==0.&&off_deck.player.dash_time_left>0.,
          "the ferry cannot launch a dash jump after the courier leaves its edge");
    adventure.add_solid_rect(10, 24, 4, 8);
    for(int side:{1,-1}) {
      auto approach = new_state(adventure);
      approach.player.x = side>0?10-kPlayerWidth-.03:14+.03;
      approach.player.y = 23.45;
      approach.player.vy = 4;
      Controls toward;
      toward.move = side;
      world_step(approach, adventure, toward, 1./120);
      check(approach.player.ledge && approach.player.ledge->side == side,
            "falling toward a clear ledge catches it from either side");
      const auto hanging = approach;
      auto shortfall = hanging;
      shortfall.player.ledge.reset();
      shortfall.player.x -= side*.29;
      shortfall.player.vy = 4;
      shortfall.player.dash_available = false;
      auto missed = shortfall;
      world_step(missed, adventure, toward, 1./120);
      Controls reach = toward;
      reach.jump_held = true;
      world_step(shortfall, adventure, reach, 1./120);
      check(!missed.player.ledge && shortfall.player.ledge &&
            std::abs(shortfall.player.x-hanging.player.x)<.001 && !shortfall.player.dash_available,
            "holding jump saves a short dash from either side without refreshing it");
      auto tapped = hanging;
      Controls down_tap = toward;
      down_tap.fast_fall_pressed = true;
      FixedStepper tap_step;
      tap_step.advance(tapped, adventure, down_tap, .001);
      tap_step.advance(tapped, adventure, toward, 1./120);
      check(!tapped.player.ledge && tapped.player.y > hanging.player.y,
            "a Down tap drops from either ledge even while holding toward it");
      world_step(approach, adventure, {}, 1./120);
      check(!approach.player.ledge && approach.player.y > hanging.player.y,
            "releasing the direction drops from a ledge");
      approach = hanging;
      Controls jump_on_release;
      jump_on_release.jump_pressed=jump_on_release.jump_held=true;
      world_step(approach, adventure, jump_on_release, 1./120);
      check(approach.player.ledge&&approach.player.ledge_climb_left>0.,
            "a jump pressed as the direction is released starts the ledge climb");
      for(int i=0;i<28;++i)world_step(approach,adventure,{},1./120);
      check(!approach.player.ledge&&approach.player.grounded&&approach.deaths==0,
            "the released-direction climb still finishes safely");
      approach=hanging;
      jump_on_release.fast_fall=true;
      world_step(approach,adventure,jump_on_release,1./120);
      check(!approach.player.ledge,"Down still drops from a ledge even when Jump is also pressed");
      approach=hanging;
      jump_on_release.fast_fall=false;
      jump_on_release.move=-side;
      world_step(approach,adventure,jump_on_release,1./120);
      check(!approach.player.ledge,"steering away still drops from a ledge even when Jump is also pressed");
      approach = hanging;
      toward.jump_pressed = toward.jump_held = true;
      world_step(approach, adventure, toward, 1./120);
      check(approach.player.ledge && approach.player.ledge_climb_left > 0 &&
            approach.player.y < hanging.player.y && approach.player.x == hanging.player.x,
            "jump starts a climb by lifting the courier before crossing");
      for(int i=0;i<21;++i) world_step(approach,adventure,{},1./120);
      check(approach.player.ledge && (approach.player.x - hanging.player.x)*side > .05,
            "the climb travels sideways across the ledge over several ticks");
      auto queued_jump=approach;
      world_step(queued_jump,adventure,{.jump_held=true,.jump_pressed=true},1./120);
      for(int i=0;i<8;++i)world_step(queued_jump,adventure,{.jump_held=true},1./120);
      check(!queued_jump.player.ledge&&!queued_jump.player.grounded&&
            queued_jump.player.vy<0&&queued_jump.player.rect().bottom()<24.&&queued_jump.deaths==0,
            "a new jump buffered near the top of either ledge takes off after the climb");
      for(int i=0;i<7;++i) world_step(approach,adventure,{},1./120);
      check(!approach.player.ledge && approach.player.grounded && approach.deaths == 0 &&
            std::abs(approach.player.rect().bottom() - 24.) < 1e-6,
            "the courier stands safely on top after climbing");
    }
    auto blocked_ledge = adventure;
    blocked_ledge.add_solid_rect(10,22,4,1);
    auto blocked = new_state(blocked_ledge);
    blocked.player.x=10-kPlayerWidth-.03;blocked.player.y=23.45;blocked.player.vy=4;
    Controls towards_block;
    towards_block.move=1;
    world_step(blocked,blocked_ledge,towards_block,1./120);
    check(!blocked.player.ledge,"a ledge without headroom keeps normal wall physics");
    auto wall = flat();
    wall.add_solid_rect(10, 20, 1, 20);
    s = new_state(wall);
    s.player.x = 7;
    s.player.y = 30;
    c = {};
    c.move = 1;
    c.dash_pressed = true;
    ticks(s, wall, c, 24);
    check(s.player.x <= 10 - kPlayerWidth + 1e-6,
          "dash cannot tunnel through one-tile wall");
    s = new_state(wall);
    s.player.x = 10 - kPlayerWidth;
    s.player.y = 32;
    s.player.vy = 2;
    c = {};
    c.move = 1;
    c.jump_pressed = true;
    c.jump_held = true;
    ticks(s, wall, c, 10);
    check(s.player.vx < 0 && s.player.x < 8.5,
          "wall jump survives held direction into wall");
    auto edge =
        flat(); // Explicit recently-left-ground state isolates coyote behavior.
    s = new_state(edge);
    s.player.y = 30;
    s.player.coyote_left = .06;
    c = {};
    c.jump_pressed = c.jump_held = true;
    ticks(s, edge, c, 1);
    check(s.player.vy < -20, "coyote jump accepted after leaving ledge");
    s = new_state(g);
    s.player.y = 40 - kPlayerHeight - .2;
    s.player.vy = 10;
    c = {};
    c.jump_pressed = c.jump_held = true;
    ticks(s, g, c, 8);
    check(s.player.vy < 0, "jump buffered just before landing");
    auto course = build_level();
    s = new_state(course);
    s.player.x = 61;
    s.player.y = 38 - kPlayerHeight;
    step = FixedStepper{};
    step.advance(s, course, {}, 1. / 120);
    check(s.checkpoint == 1, "safe checkpoint activates");
    s.player.y = 60;
    const double fall_time=s.elapsed;
    Controls falling;
    falling.move=1;
    step.advance(s, course, falling, .1);
    check(s.deaths==1&&s.player.x==s.spawn_x&&s.player.y==s.spawn_y&&s.player.dash_available&&
              step.accumulator==0.&&std::abs(s.elapsed-fall_time-1./120)<1e-8,
          "a hazard respawn ends a slow frame at the checkpoint");
    step.advance(s, course, falling, 1./120);
    check(s.deaths==1&&s.player.x>s.spawn_x,"held movement resumes on the next frame after a fall");
    {
      auto room=iceworld::build_room(8,37,0);
      auto runner=new_state(room);
      const auto checkpoint=std::find_if(room.checkpoint_points.begin(),room.checkpoint_points.end(),
        [&](const auto &point){
          const Rect courier{point.first,point.second,kPlayerWidth,kPlayerHeight};
          return std::ranges::any_of(room.sweets,[&](const auto &token){
            return courier.intersects(token_pickup_bounds(token.first,token.second));
          });
        });
      check(checkpoint!=room.checkpoint_points.end(),
            "the Harbor checkpoint overlaps an uncollected token");
      runner.checkpoint=int(checkpoint-room.checkpoint_points.begin());
      runner.spawn_x=checkpoint->first;
      runner.spawn_y=checkpoint->second;
      FixedStepper retry;
      retry.advance(runner,room,{.restart=true},.1);
      check(runner.deaths==1&&runner.sweets_count()==0&&retry.accumulator==0.,
            "the retry tick does not pick up a token at the return lamp");
      retry.advance(runner,room,{},1./120);
      check(runner.sweets_count()==1,"a live step at the lamp collects the overlapping token");
    }
    s = new_state(course);
    step = FixedStepper{};
    int jumps = 0, dashes = 0;
    std::ofstream trace;
    trace << "tick,x,y,jump,dash\n";
    // A modest look-ahead player uses ordinary inputs; no teleporting or
    // disabled hazards.
    for (int i = 0; i < 120 * 90 && !s.won; ++i) {
      c = {};
      c.move = 1;
      c.jump_held = true;
      auto &p = s.player;
      int foot = int(std::floor(p.y + kPlayerHeight + .05));
      bool trouble = false;
      for (double dx = 1; dx <= 2.5; dx += .5) {
        int x = int(p.x + kPlayerWidth + dx);
        trouble |= course.solid_at(x, foot - 1) ||
                   course.hazard_at(x, foot - 1) || !course.solid_at(x, foot);
      }
      if (p.grounded && trouble) {
        c.jump_pressed = true;
        ++jumps;
      }
      int x = int(p.x + kPlayerWidth + 1);
      if (!p.grounded && p.vy >= 0 && !course.solid_at(x, 38) &&
          p.dash_available) {
        c.dash_pressed = true;
        ++dashes;
      }
      step.advance(s, course, c, 1. / 120);
      trace << i << ',' << p.x << ',' << p.y << ',' << c.jump_pressed << ','
            << c.dash_pressed << '\n';
    }
    std::cout << "Route x=" << s.player.x << " deaths=" << s.deaths
              << " jumps=" << jumps << " dashes=" << dashes
              << " cp=" << s.checkpoint << '\n';
    check(s.won && s.deaths == 0 && s.checkpoint == 2,
          "entire course beatable with ordinary inputs and zero deaths");
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
  }
}
