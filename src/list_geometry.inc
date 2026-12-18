// Geometry from GDIEngine 0.8.45.
void list_geometry(GlyphCanvas& c,ListGlyph icon){
 auto p=[](int x,int y){return Point{x,y};};
 auto line=[&](std::initializer_list<Point> a){c.path(a);};
 auto ellipse=[&](int a,int top,int e,int f){c.circle((a+e)/2,(top+f)/2,(e-a)/2);};
 auto rect=[&](int a,int top,int e,int f){c.rounded(a,top,e,f,4);};
 auto curve=[&](std::initializer_list<Point> a){if(a.size()<4)return;auto i=a.begin(); // all existing paths contain complete cubic segments
  // Use the original control points without allocating a vector.
  for(auto j=i+1;a.end()-j>=3;j+=3){c.curve(static_cast<int>(i->x),static_cast<int>(i->y),{j[0],j[1],j[2]});i=j+2;}
 };
 switch(icon){
 default: break;

case ListGlyph::Refresh: action_geometry::action_glyph<action_geometry::ActionIcon::Refresh>(c);break;

case ListGlyph::Sun: technical_geometry::sun(c);break;

case ListGlyph::Moon: curve({p(13,2),p(0,3),p(0,22),p(13,22),p(17,22),p(21,19),p(22,15),p(12,19),p(6,10),p(13,2)});break;

case ListGlyph::Close: line({p(5,5),p(19,19)});line({p(19,5),p(5,19)});break;

case ListGlyph::FolderMinus: line({p(2,20),p(2,5),p(9,5),p(12,8),p(22,8),p(22,20),p(2,20)});line({p(8,14),p(16,14)});break;

case ListGlyph::Drive: line({p(2,15),p(6,4),p(18,4),p(22,15),p(22,20),p(2,20),p(2,15),p(22,15)});line({p(6,17),p(8,17)});line({p(11,17),p(13,17)});break;

case ListGlyph::Eye:
case ListGlyph::EyeOff:
 curve({p(2,12),p(8,2),p(16,2),p(22,12),p(16,22),p(8,22),p(2,12)});ellipse(9,9,15,15);if(icon==ListGlyph::EyeOff)line({p(2,2),p(22,22)});break;

case ListGlyph::Down: line({p(5,9),p(12,16),p(19,9)});break;

case ListGlyph::Up: line({p(5,15),p(12,8),p(19,15)});break;

case ListGlyph::Circle: ellipse(3,3,21,21);break;

case ListGlyph::CircleCheck: c.filled_circle(12,12,10);c.white_path({p(check_geometry::ax,check_geometry::ay),p(check_geometry::bx,check_geometry::by),p(check_geometry::cx,check_geometry::cy)});break;

case ListGlyph::Partial: rect(3,3,21,21);line({p(7,12),p(17,12)});break;

case ListGlyph::Stop: rect(5,5,19,19);break;

case ListGlyph::Info: action_geometry::action_glyph<action_geometry::ActionIcon::Info>(c);break;

case ListGlyph::Check:
case ListGlyph::Square:
 rect(3,3,21,21);if(icon==ListGlyph::Check)line({p(check_geometry::ax,check_geometry::ay),p(check_geometry::bx,check_geometry::by),p(check_geometry::cx,check_geometry::cy)});break;
 }
}
