// A 16 by 16 bust uses the same half-block pixels and costume colours as
// the residents on the street. Compact dialogue keeps the entire text area.
  void draw_resident_portrait(int top,int speaker,bool speaking) {
    const bool courier=speaker==iceberg::CourierSpeaker;
    const int id=courier?7:std::clamp(speaker,0,6);
    const auto &v=state_.adventure;
    const uint32_t accent=courier?courier_cap():iceberg::Npcs[size_t(id)].color;
    const uint32_t coat=courier?0xc68a42:resident_coat[id];
    const uint32_t hair=courier?0x51474b:resident_hair[id];
    const uint32_t dark=0x291e2a,skin=0xe6b28a,shade=0xbb7d63,light=0xffdbad;
    const auto trim=blend_light(coat,0x101521,.49);
    const auto shine=blend_light(hair,0xffddb5,.28);
    const auto sky=blend_light(iceberg_base_background(),accent,.15);
    uint32_t art[16][16]{};
    auto line=[&](int y,int from,int to,uint32_t color){
      for(int x=from;x<=to;++x)art[y][x]=color;
    };
    for(int y=0;y<16;++y)
      line(y,0,15,blend_light(sky,iceberg_base_background(),y/22.));
    // Neck, shoulders, collar and lapels.
    line(12,6,9,shade);
    for(int y=13;y<16;++y) {
      int edge=(15-y)*2;
      line(y,edge,15-edge,trim);line(y,edge+1,13-edge,coat);
      line(y,6,9,shade);line(y,5+y-13,6+y-13,accent);line(y,10-y+13,11-y+13,accent);
    }
    if(id==1||id==6||courier)for(int y=13;y<=15;++y)line(y,y-9,y-8,id==1?0x444752:0x8c5343);
    if(id==2||id==3)art[15][11]=accent;
    // A three-quarter face, lit by the quay to the right.
    for(int y=2;y<=11;++y) {
      int edge=y==2?5:y==3||y==11?4:3;
      line(y,edge,15-edge,hair);
      if(y<4)continue;
      int jaw=y==11?2:y==10?1:0;
      line(y,4+jaw,12-jaw,shade);
      line(y,6+jaw,12-jaw,skin);
    }
    line(7,3,4,skin);art[8][4]=shade;
    line(8,9,10,light);art[9][9]=shade;
    line(5,6,7,hair);line(5,10,11,hair);
    const bool blink=std::fmod(v.presentation_time+id*.53,4.7)<.12;
    for(int x:{7,11}) {
      art[6][x]=dark;
      if(!blink)art[7][x]=dark;
      else art[6][x-1]=dark;
    }
    const bool talking=speaking&&int(v.presentation_time*8.)%3==1;
    line(10,8,9,talking?dark:0x96534c);
    if(talking)line(11,8,9,0xac5b50);
    if(id==0||id==3||id==4) {
      // Tied hair, bun and reading glasses.
      line(1,5,10,hair);line(2,4,11,hair);line(3,3,12,hair);
      line(4,4,7,hair);line(5,4,5,hair);line(2,6,9,shine);
      if(id==0) {
        for(int y=3;y<=10;++y)line(y,2,3,hair);
        line(6,1,2,accent);line(7,1,2,accent);art[9][3]=accent;
        line(13,5,10,accent);line(14,7,10,accent);
      } else {
        line(0,4,7,hair);line(1,3,7,hair);line(2,3,7,hair);
        const auto frame=id==4?0x6c5964u:0x544658u;
        line(5,5,13,frame);
        for(int x:{5,9,13})line(6,x,x,frame);
        line(7,5,8,frame);line(7,10,13,frame);
        art[6][6]=art[6][10]=0xf0dfc5;
        if(id==4)line(12,5,10,0xeee1c9);
        else art[9][3]=0xf4cd87;
      }
    } else if(id==6) {
      for(int y=3;y<=12;++y)line(y,2,3,trim);
      line(1,5,10,trim);line(2,3,12,coat);line(3,3,13,accent);
      line(10,5,11,trim);line(11,4,12,coat);line(12,3,11,accent);
    } else {
      const auto hat=id==2?coat:id==5?0xad8553u:accent;
      line(1,5,10,hat);line(2,3,12,hat);line(3,3,12,trim);
      line(4,id==5?0:4,id==5?15:14,hat);
      line(2,5,8,blend_light(hat,0xffefb8,.38));
      if(id==1) {
        line(10,5,11,hair);line(11,6,10,hair);line(12,7,9,hair);
        line(9,7,10,hair);art[10][9]=dark;
      } else if(id==2) {
        art[2][9]=art[3][9]=accent;
        line(9,7,11,0x584447);line(10,6,7,0x584447);line(10,10,11,0x584447);
      } else if(id==5) {
        art[0][4]=art[1][5]=art[0][7]=art[1][6]=accent;
        for(int x:{6,8,11})art[8][x]=shade;
      } else {
        line(12,5,11,(v.cosmetics&iceberg::HarborScarf)?0x7bd9b7:accent);
        art[3][10]=light;
      }
    }
    for(int y=0;y<16;y+=2)for(int x=0;x<16;++x)
      put(top+y/2,3+x,{"▀",Color::Text,false,false,0,art[y][x],art[y+1][x]});
  }
