// Small two-colour cell sprites. Half blocks give six pixel rows in three
// terminal rows, keeping the visible feet and body close to the collision box.
  void pixel_sprite(int row,int col,const std::vector<std::array<uint32_t,4>> &pixels) {
    for(size_t y=0;y+1<pixels.size();y+=2)for(int x=0;x<4;++x) {
      uint32_t top=pixels[y][size_t(x)],bottom=pixels[y+1][size_t(x)];
      if(!top&&!bottom)continue;
      int r=row+int(y/2),c=col+x;
      if(r<4||r>=rows_-3||c<0||c>=cols_)continue;
      uint32_t bg=buffer_[r][c].background?buffer_[r][c].background:iceberg_base_background();
      if(!top)put(r,c,{"▄",Color::Text,false,false,0,bottom,bg});
      else if(!bottom)put(r,c,{"▀",Color::Text,false,false,0,top,bg});
      else put(r,c,{"▀",Color::Text,false,false,0,top,bottom});
    }
  }
  inline static constexpr uint32_t resident_hair[]={0x654b46,0xd79743,0x394a69,0x8b8990,0xd2c5a8,0x665544,0x433d49};
  inline static constexpr uint32_t resident_coat[]={0x93717c,0x76838a,0x537b93,0x8f829b,0x698c8b,0x769768,0x5ba6ae};
  uint32_t courier_cap() const {
    static constexpr uint32_t caps[]={0xe4ad68,0xdab0d5,0x88d3d9,0xc9bb85,0xabbcf4,0xb8dfb7,0xe99462,0xdce9ef};
    const auto &v=state_.adventure;
    if(grid_.adventure_level&&grid_.district>=0&&grid_.district<iceberg::DistrictCount&&
       (v.task_items[1]&iceberg::market_purchase_bit(grid_.district,0)))
      return iceberg::Markets[size_t(grid_.district)].cap_color;
    return caps[std::clamp(v.outfit,0,7)];
  }
  void resident_sprite(int id,int x,int feet) {
    const auto &npc=iceberg::Npcs[size_t(id)];
    if(id==7) {
      pixel_sprite(feet-3,x,{{0,0x75888c,0x75888c,0},{0x75888c,0x172329,0xe4ad68,0x75888c},
        {0x75888c,0xabc0bf,0xabc0bf,0x75888c},{0x75888c,0x27373d,0x27373d,0x75888c},
        {0,0x75888c,0x75888c,0},{0,0x4e6268,0x4e6268,0}});return;
    }
    uint32_t h=resident_hair[id],coat=resident_coat[id],skin=0xd9ac89,leg=0x55616f,boot=0xa3abb0;
    uint32_t paper=0xe8dbb2,metal=0xb3c3c8;
    bool gesture=(state_.adventure.reacting_npc==id&&state_.adventure.npc_reaction_left>0)||int(state_.adventure.presentation_time*.65+id)%5==0;
    std::vector<std::array<uint32_t,4>> pixels;
    switch(id) {
    case 0: // Dispatcher's tied hair, scarf and delivery clipboard.
      pixels={{0,h,h,0},{h,skin,skin,0},{0,skin,h,0},{coat,coat,npc.color,0},
        {skin,coat,paper,paper},{0,coat,paper,paper},{0,leg,leg,0},{boot,0,boot,0}};break;
    case 1: // Mechanic's cap, open overalls and steel tool.
      pixels={{0,h,h,0},{h,h,h,0},{0,skin,skin,0},{skin,coat,skin,metal},
        {coat,paper,coat,metal},{0,coat,coat,skin},{0,leg,leg,0},{boot,0,boot,0}};break;
    case 2: // Conductor's peaked cap and brass-buttoned long coat.
      pixels={{0,coat,coat,0},{coat,paper,coat,coat},{0,skin,h,0},{0,coat,coat,0},
        {skin,coat,paper,skin},{0,coat,paper,0},{0,leg,leg,0},{boot,0,boot,0}};break;
    case 3: // Administrator's bun, spectacles and large folder.
      pixels={{0,h,h,h},{0,skin,metal,0},{0,skin,h,0},{coat,coat,coat,0},
        {paper,paper,coat,skin},{paper,paper,coat,0},{0,leg,leg,0},{boot,0,boot,0}};break;
    case 4: // Archivist's pale hair and book held open in both hands.
      pixels={{0,h,h,0},{h,skin,h,0},{0,skin,skin,0},{0,coat,coat,0},
        {skin,paper,paper,skin},{0,paper,paper,0},{0,leg,leg,0},{boot,0,boot,0}};break;
    case 5: // Gardener's brimmed hat, apron and warm terracotta basket.
      pixels={{0,h,h,0},{h,h,h,h},{0,skin,skin,0},{skin,coat,paper,0},
        {0,paper,paper,skin},{0,paper,0xb78b62,0xb78b62},{0,leg,leg,0},{boot,0,boot,0}};break;
    default: // Rival's hood, contrasting shoulder strap and courier bag.
      pixels={{0,coat,coat,0},{coat,skin,h,0},{0,skin,coat,0},{0,npc.color,coat,0},
        {skin,coat,npc.color,0x9b7864},{0,coat,coat,0x9b7864},{0,leg,leg,0},{boot,0,boot,0}};break;
    }
    if(gesture){pixels[3][0]=skin;pixels[4][0]=0;}
    pixel_sprite(feet-4,x,pixels);
  }
  void courier_sprite(int x,int feet,uint32_t coat) {
    const auto &p=state_.player;const auto &v=state_.adventure;
    uint32_t skin=0xe0b394,bag=(v.cosmetics&iceberg::SignalSatchel)?0xd47755:0x9b7864;
    if(grid_.adventure_level&&grid_.district>=0&&grid_.district<iceberg::DistrictCount) {
      const auto &market=iceberg::Markets[size_t(grid_.district)];
      if(v.task_items[1]&iceberg::market_purchase_bit(grid_.district,1))bag=market.pack_color;
    }
    uint32_t boot=(v.cosmetics&iceberg::DockBoots)?0xa693d8:0xc1cbd0,leg=0x55616f;
    uint32_t body=p.can_dash()&&!grid_.dash_locked()?0xf5cd79:0x83c5ce;
    std::vector<std::array<uint32_t,4>> pixels{{0,coat,coat,0},{0,skin,0x51474b,0},
      {bag,body,body,0},{bag,body,body,skin},{0,leg,leg,0},{boot,0,boot,0}};
    if(p.ledge) {
      const bool stepping=p.ledge_climb_left>0.&&p.ledge_climb_left<kLedgeClimbTime*.45;
      pixels=stepping
        ? std::vector<std::array<uint32_t,4>>{{0,coat,coat,0},{0,skin,0x51474b,0},{bag,body,body,skin},
          {bag,body,leg,0},{0,leg,boot,0},{0,boot,0,0}}
        : std::vector<std::array<uint32_t,4>>{{0,coat,coat,skin},{0,skin,0x51474b,skin},{bag,body,body,skin},
          {bag,body,body,0},{0,leg,leg,0},{0,boot,0,boot}};
    } else if(p.vine>=0) {
      pixels={{0,coat,coat,skin},{0,skin,0x51474b,body},{bag,body,body,skin},
        {bag,body,body,0},{0,leg,leg,boot},{0,boot,0,0}};
    } else if(p.dash_time_left>0&&std::abs(p.vx)>8) {
      // Tuck the satchel and lean into a horizontal or diagonal burst.
      pixels={{0,0,coat,coat},{0,bag,skin,0x51474b},{skin,body,body,body},
        {leg,leg,body,skin},{boot,0,leg,0},{0,boot,0,0}};
    } else if(!p.grounded) {
      if(p.vy < -4) {
        pixels[2][3]=skin;pixels[3][3]=0;
        pixels[4]={leg,leg,leg,boot};pixels[5]={boot,0,0,0};
      } else if(p.vy>4) {
        pixels[1][3]=skin;pixels[2][3]=body;pixels[3][3]=0;
        pixels[4]={0,leg,leg,0};pixels[5]={0,boot,0,boot};
      } else {
        pixels[4]={leg,leg,leg,leg};pixels[5]={boot,0,0,boot};
      }
    } else if(state_.dust.life>.17&&state_.dust.strength>.25) {
      pixels={{0,0,0,0},{0,coat,coat,0},{bag,skin,0x51474b,0},
        {bag,body,body,skin},{leg,body,body,leg},{boot,0,0,boot}};
    } else if(std::abs(p.vx)>2) {
      // A stride covers two alternating footfalls. Use the same distance
      // accumulator as the footstep sounds so the boots plant on the beat.
      const bool passing=state_.step_distance>kFootstepSpacing*.5;
      if(state_.step_variant%2) {
        pixels[2][3]=skin;pixels[3][3]=0;
        if(passing){pixels[4]={boot,leg,leg,0};pixels[5]={0,0,boot,0};}
        else {pixels[4]={0,leg,leg,0};pixels[5]={boot,0,0,boot};}
      } else {
        pixels[3]={bag,skin,body,0};
        if(passing){pixels[4]={0,leg,leg,boot};pixels[5]={0,boot,0,0};}
        else {pixels[4]={leg,leg,leg,0};pixels[5]={boot,0,0,boot};}
      }
    }
    if(v.pickup_left>.4&&p.grounded) {
      pixels={{0,0,0,0},{0,coat,coat,0},{bag,skin,body,0},{bag,body,body,skin},{0,leg,leg,skin},{boot,0,boot,0}};
    }
    const bool scarf=v.cosmetics&iceberg::HarborScarf;
    if(scarf)pixels[1][0]=0x7bd9b7;
    // Keep the loose end outside the face even when facing left. It bends
    // upward in free fall and trails below the shoulder on takeoff.
    if(!p.ledge&&p.vine<0&&std::abs(p.vx)>8&&p.facing*p.vx>0) {
      const uint32_t silk=scarf?0x7bd9b7:coat;
      const int tail=p.facing>0?x-1:x+4;
      const bool high=p.vy>4||(p.vy>=-4&&int(state_.elapsed*9)%2);
      for(int i=0;i<(p.dash_time_left>0?4:2);++i) {
        int col=tail-i*p.facing,row=feet-2;
        if(!scenery_space(col,row))break;
        put(row,col,{high?"▀":"▄",Color::Decor,false,false,0,
          blend_light(silk,iceberg_base_background(),.19*i)});
      }
    }
    if(p.facing<0)for(auto &row:pixels)std::reverse(row.begin(),row.end());
    pixel_sprite(feet-3,x,pixels);
    if(v.cosmetics&0x3f0000u)paint_text(feet-2,x+1,"✦",0xf3ce82);
  }
