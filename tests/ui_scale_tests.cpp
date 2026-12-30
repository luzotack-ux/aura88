#include "../Source/UiScale.h"
#include <cmath>
#include <iostream>
int main(){using namespace aura::ui;auto a=layout(defaultWidth,defaultHeight),b=layout(baseWidth,baseHeight),c=layout(maxWidth,maxHeight),d=layout(1200,440),e=layout(800,880);auto eq=[](float x,float y){return std::abs(x-y)<.001f;};if(!eq(a.scale,1.4f)||!eq(a.x,0)||!eq(a.y,0)||!eq(b.scale,1)||!eq(c.scale,2)||!eq(d.scale,1)||!eq(d.x,200)||!eq(e.scale,1)||!eq(e.y,220))return 1;std::cout<<"PASS logical editor scale and centering\n";}
