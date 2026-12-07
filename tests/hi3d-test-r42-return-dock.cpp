#include "hi3d-TrackedInput.h"
#include <cassert>
#include <iostream>
using Tabletop::ReturnDock;
int main(){
 ReturnDock dock;const float r=ReturnDock::Radius(.14f,.08f);
 assert(r>.07f&&r<.09f);
 assert(!dock.Update({0,0,0},r)&&!dock.ShouldReturn(true));
 assert(!dock.Update({.32f,.10f,0},r));
 assert(dock.departed&&!dock.ShouldReturn(true));
 assert(!dock.Update({r*.5f,.15f,0},r)); // over home but too high
 assert(!dock.Update({r*1.1f,.08f,0},r)); // close, outside the marker
 assert(dock.Update({r*.5f,.08f,0},r));
 assert(!dock.ShouldReturn(false)); // tracking interruption is not a placement command
 assert(dock.ShouldReturn(true));
 dock.Reset();assert(!dock.ShouldReturn(true));
 assert(!dock.Update({0,.10f,0},r)); // inspecting in place does not erase rotation
 assert(!dock.ShouldReturn(true));
 assert(!dock.Update({NAN,0,0},r));
 assert(ReturnDock::Radius(.001f,.001f)==.025f);
 std::cout<<"PASS return dock: deliberate trip, visible home zone, height limit, interrupted carry and in-place inspection\n";
}
