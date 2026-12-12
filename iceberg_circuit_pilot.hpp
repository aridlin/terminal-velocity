#pragma once
// Recorded controller inputs shared by solo and authoritative multiplayer tests.
inline Controls circuit_input(int district,int tick) {
  Controls c;c.move=1;
  auto jump=[&](int from,int to){
    c.jump_pressed|=tick==from;
    c.jump_held|=tick>=from&&tick<=to;
  };
  switch(district) {
    case 0:c.fast_fall=tick==104;jump(135,220);c.dash_pressed=tick==185;break;
    case 1:c.fast_fall=tick==128;jump(128,218);jump(280,368);break;
    case 2:jump(135,250);jump(280,365);break;
    case 3:c.fast_fall=tick==119;if(tick>=120&&tick<=154)c.move=0;
           jump(228,326);c.dash_pressed=tick==278;break;
    case 4:jump(77,142);jump(226,320);break;
    case 5:jump(58,115);c.fast_fall=tick==266;jump(306,390);break;
  }
  return c;
}
