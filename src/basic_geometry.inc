// Geometry from GDIEngine 0.8.45, Abel Elias Ledo Amachi.
void file_outline(GlyphCanvas& c){c.path({{5,2},{15,2},{20,7},{20,22},{5,22},{5,2}});c.path({{15,2},{15,7},{20,7}});}
void geometry(GlyphCanvas& c,Glyph glyph) {
    switch(glyph) {
    case Glyph::System:
        c.rounded(3,3,21,16,3); c.line(12,16,12,21); c.line(7,21,17,21); break;
    case Glyph::Memory:
        c.rounded(2,5,22,17,3); for(int x:{6,10,14,18}) {c.line(x,9,x,13);c.line(x,17,x,20);} break;
    case Glyph::Graphics:
        technical_geometry::gpu(c); break;
    case Glyph::Report:
        file_outline(c); c.line(8,11,17,11); c.line(8,15,17,15); if(c.size_pixels()>20)c.line(8,19,14,19); break;
    case Glyph::Refresh:
        action_geometry::action_glyph<action_geometry::ActionIcon::Refresh>(c); break;
    case Glyph::Save:
        action_geometry::action_glyph<action_geometry::ActionIcon::Save>(c); break;
    case Glyph::Search: c.circle(10,10,7);c.line(15,15,21,21); break;
    case Glyph::Filter: c.path({{3,4},{21,4},{14,13},{14,21},{10,18},{10,13},{3,4}}); break;
    case Glyph::Copy: technical_geometry::copy(c); break;
    case Glyph::Paste: technical_geometry::paste(c); break;
    case Glyph::Add: c.line(12,4,12,20);c.line(4,12,20,12); break;
    case Glyph::Remove: c.line(4,12,20,12); break;
    case Glyph::Delete: action_geometry::action_glyph<action_geometry::ActionIcon::Trash>(c); break;
    case Glyph::Edit: c.path({{3,21},{5,14},{16,3},{21,8},{10,19},{3,21}});c.line(13,6,18,11); break;
    case Glyph::Folder: c.path({{2,5},{9,5},{12,8},{22,8},{22,20},{2,20},{2,5}}); break;
    case Glyph::FolderOpen: c.path({{2,20},{2,5},{9,5},{12,8},{20,8},{20,11}});c.path({{2,20},{6,11},{22,11},{18,20},{2,20}}); break;
    case Glyph::File: file_outline(c); break;
    case Glyph::FileAdd: file_outline(c);c.line(9,14,16,14);c.line(12,10,12,18); break;
    case Glyph::Wifi: c.curve(2,8,{{7,2},{17,2},{22,8}});c.curve(5,12,{{9,8},{15,8},{19,12}});c.curve(8,16,{{10,14},{14,14},{16,16}});c.filled_circle(12,20,1); break;
    case Glyph::Bluetooth: technical_geometry::bluetooth(c); break;
    case Glyph::Ethernet: c.path({{3,5},{21,5},{21,16},{16,16},{16,20},{8,20},{8,16},{3,16},{3,5}});if(c.size_pixels()<=20){for(int x:{8,12,16})c.line(x,6,x,10);}else{for(int x:{7,10,13,16})c.line(x,6,x,10); } break;
    case Glyph::Usb: technical_geometry::usb(c); break;
    case Glyph::Drive: c.rounded(3,3,21,21,3);c.circle(12,10,4);c.line(12,10,17,15);if(c.size_pixels()>20)c.filled_circle(17,18,1); break;
    case Glyph::Mouse: c.rounded(6,2,18,22,10);c.line(12,2,12,10);c.line(6,10,18,10); break;
    case Glyph::BarChart: c.path({{3,3},{3,21},{22,21}});c.line(8,17,8,13);c.line(13,17,13,9);c.line(18,17,18,5); break;
    case Glyph::HistoryChart: c.path({{3,3},{3,21},{22,21}});c.path({{4,15},{7,10},{11,17},{15,7},{18,11},{22,4}}); break;
    case Glyph::CurveEditor: c.path({{3,3},{3,21},{22,21}});c.path({{4,17},{10,14},{15,6},{22,6}});for(auto p:{Point{4,17},Point{10,14},Point{15,6},Point{22,6}})c.filled_circle(p.x,p.y,1); break;
    case Glyph::Activity: c.path({{2,12},{7,12},{10,4},{14,20},{17,12},{22,12}}); break;
    case Glyph::Temperature: technical_geometry::temperature(c); break;
    case Glyph::Warning: c.path({{12,3},{22,21},{2,21},{12,3}});c.line(12,8,12,14);c.filled_circle(12,17,1); break;
    case Glyph::Error: c.circle(12,12,10);c.line(8,8,16,16);c.line(16,8,8,16); break;
    case Glyph::Success: c.circle(12,12,10);c.path({{6,12},{10,16},{18,7}}); break;
    case Glyph::Pause: c.line(9,5,9,19);c.line(15,5,15,19); break;
    case Glyph::Lock: technical_geometry::lock(c,true); break;
    case Glyph::Unlock: technical_geometry::lock(c,false); break;
    case Glyph::Terminal: technical_geometry::terminal(c); break;
    case Glyph::Tree: c.path({{4,3},{4,19},{9,19}});c.line(4,10,9,10);c.rounded(9,7,21,12,2);c.rounded(9,16,21,21,2); break;
    case Glyph::Archive: file_outline(c); for(int y:{5,9,13,17})c.line(11,y,13,y);break;
    case Glyph::Package: c.path({{3,7},{12,2},{21,7},{21,17},{12,22},{3,17},{3,7},{12,12},{21,7}});c.line(12,12,12,22);c.line(7,5,16,10);break;
    case Glyph::CodeFile: file_outline(c);c.path({{10,10},{7,13},{10,16}});c.path({{15,10},{18,13},{15,16}});break;
    case Glyph::ImageFile: file_outline(c);c.circle(9,10,1);c.path({{7,18},{11,13},{14,16},{16,13},{19,18}});break;
    case Glyph::VideoFile: file_outline(c);c.path({{9,10},{16,14},{9,18},{9,10}});break;
    case Glyph::AudioFile: file_outline(c);c.path({{11,17},{11,10},{16,9},{16,15}});c.filled_circle(9,17,2);c.filled_circle(14,15,2);break;
    case Glyph::TableFile: file_outline(c);c.path({{7,10},{18,10},{18,19},{7,19},{7,10}});c.line(7,14,18,14);c.line(12,10,12,19);break;
    case Glyph::PdfFile: file_outline(c);c.path({{8,17},{11,9},{14,17},{8,17},{17,14}});break;
    case Glyph::FolderAdd: geometry(c,Glyph::Folder);c.line(12,11,12,17);c.line(9,14,15,14);break;
    case Glyph::Home: c.path({{3,11},{12,3},{21,11}});c.path({{5,10},{5,21},{10,21},{10,15},{14,15},{14,21},{19,21},{19,10}});break;
    case Glyph::Sort: c.path({{3,8},{7,4},{11,8}});c.line(7,4,7,20);c.path({{13,16},{17,20},{21,16}});c.line(17,4,17,20);break;
    case Glyph::ChevronRight: c.path({{9,5},{16,12},{9,19}});break;
    default:break;
    }
}
