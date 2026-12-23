#pragma once
#include <vidui/vidui.h>
#include <span>
namespace vidui {
// Each icon uses a 20x20 vector coordinate system. {-1,-1} lifts the pen;
// continuous points form open/closed polylines. No font or image dependency.
struct IconPoint { float x,y; };
inline constexpr IconPoint logo[]={{0,3},{5,3},{9.45f,11.33f},{13.89f,3},{18.89f,3},{11.67f,16.33f},{6.67f,16.33f},{-1,-1},{12.22f,16.33f},{15.56f,9.67f},{20,16.33f}};
inline constexpr IconPoint home[]={{1,10},{10,2},{19,10},{-1,-1},{3,8},{3,18},{8,18},{8,12},{12,12},{12,18},{17,18},{17,8}};
inline constexpr IconPoint media[]={{2,3},{18,3},{18,17},{2,17},{2,3},{-1,-1},{2,13},{7,8},{11,13},{14,10},{18,15},{-1,-1},{14,6},{16,6}};
inline constexpr IconPoint edit[]={{2,3},{18,3},{18,17},{2,17},{2,3},{-1,-1},{2,8},{18,8},{-1,-1},{2,12},{18,12},{-1,-1},{8,3},{8,17}};
inline constexpr IconPoint motion[]={{10,2},{18,10},{10,18},{2,10},{10,2},{-1,-1},{5,10},{15,10}};
inline constexpr IconPoint color[]={{10,2},{14,3},{17,6},{18,10},{17,14},{14,17},{10,18},{6,17},{3,14},{2,10},{3,6},{6,3},{10,2},{-1,-1},{10,2},{10,18},{-1,-1},{2,10},{18,10}};
inline constexpr IconPoint audio[]={{1,10},{4,10},{6,3},{9,17},{12,5},{15,14},{17,10},{19,10}};
inline constexpr IconPoint export_[]={{10,2},{10,13},{-1,-1},{6,6},{10,2},{14,6},{-1,-1},{2,11},{2,18},{18,18},{18,11}};
inline constexpr IconPoint folder[]={{2,5},{8,5},{10,7},{18,7},{18,17},{2,17},{2,5}};
inline constexpr IconPoint settings[]={{10,2},{13,3},{14,6},{17,7},{18,10},{17,13},{14,14},{13,17},{10,18},{7,17},{6,14},{3,13},{2,10},{3,7},{6,6},{7,3},{10,2},{-1,-1},{10,7},{13,10},{10,13},{7,10},{10,7}};
inline constexpr IconPoint grid[]={{2,2},{8,2},{8,8},{2,8},{2,2},{-1,-1},{12,2},{18,2},{18,8},{12,8},{12,2},{-1,-1},{2,12},{8,12},{8,18},{2,18},{2,12},{-1,-1},{12,12},{18,12},{18,18},{12,18},{12,12}};
inline constexpr IconPoint list[]={{2,4},{18,4},{-1,-1},{2,10},{18,10},{-1,-1},{2,16},{18,16}};
inline constexpr IconPoint search[]={{8,2},{12,3},{14,6},{14,10},{12,13},{8,14},{4,13},{2,10},{2,6},{4,3},{8,2},{-1,-1},{12,12},{18,18}};
inline constexpr IconPoint plus[]={{10,3},{10,17},{-1,-1},{3,10},{17,10}};
inline constexpr IconPoint more[]={{3,10},{5,10},{-1,-1},{9,10},{11,10},{-1,-1},{15,10},{17,10}};
inline constexpr IconPoint play[]={{6,3},{16,10},{6,17},{6,3}};
inline constexpr IconPoint pause[]={{6,3},{6,17},{-1,-1},{14,3},{14,17}};
inline constexpr IconPoint prev[]={{4,3},{4,17},{-1,-1},{16,3},{7,10},{16,17},{16,3}};
inline constexpr IconPoint next[]={{16,3},{16,17},{-1,-1},{4,3},{13,10},{4,17},{4,3}};
inline constexpr IconPoint monitor[]={{2,3},{18,3},{18,15},{2,15},{2,3},{-1,-1},{10,15},{10,18},{-1,-1},{6,18},{14,18}};
inline constexpr IconPoint volume[]={{2,7},{6,7},{11,3},{11,17},{6,13},{2,13},{2,7},{-1,-1},{14,6},{17,10},{14,14}};
inline constexpr IconPoint expand[]={{2,8},{2,2},{8,2},{-1,-1},{12,2},{18,2},{18,8},{-1,-1},{18,12},{18,18},{12,18},{-1,-1},{8,18},{2,18},{2,12}};
inline constexpr IconPoint check[]={{3,10},{8,15},{17,5}};
inline constexpr IconPoint close[]={{4,4},{16,16},{-1,-1},{16,4},{4,16}};
inline constexpr IconPoint minimize[]={{3,13},{17,13}};
inline constexpr IconPoint maximize[]={{4,4},{16,4},{16,16},{4,16},{4,4}};
inline constexpr IconPoint restore[]={{7,4},{16,4},{16,13},{-1,-1},{4,7},{13,7},{13,16},{4,16},{4,7}};
inline constexpr IconPoint cursor[]={{4,2},{16,11},{10,12},{7,18},{4,2}};
inline constexpr IconPoint razor[]={{3,17},{17,3},{-1,-1},{7,3},{17,13},{-1,-1},{3,7},{13,17}};
inline constexpr IconPoint snap[]={{3,3},{3,11},{5,15},{10,18},{15,15},{17,11},{17,3},{12,3},{12,11},{10,13},{8,11},{8,3},{3,3}};
inline constexpr IconPoint undo[]={{3,8},{8,3},{-1,-1},{3,8},{8,13},{-1,-1},{3,8},{13,8},{17,11},{18,15}};
inline constexpr IconPoint redo[]={{17,8},{12,3},{-1,-1},{17,8},{12,13},{-1,-1},{17,8},{7,8},{3,11},{2,15}};
inline constexpr IconPoint eye[]={{1,10},{5,6},{10,4},{15,6},{19,10},{15,14},{10,16},{5,14},{1,10},{-1,-1},{10,7},{13,10},{10,13},{7,10},{10,7}};
inline constexpr IconPoint lock[]={{5,8},{5,5},{7,2},{13,2},{15,5},{15,8},{-1,-1},{3,8},{17,8},{17,18},{3,18},{3,8}};
inline constexpr IconPoint chevron[]={{5,7},{10,12},{15,7}};
inline constexpr IconPoint sliders[]={{4,2},{4,18},{-1,-1},{10,2},{10,18},{-1,-1},{16,2},{16,18},{-1,-1},{1,7},{7,7},{-1,-1},{7,13},{13,13},{-1,-1},{13,5},{19,5}};
inline constexpr IconPoint clock[]={{10,2},{14,3},{17,6},{18,10},{17,14},{14,17},{10,18},{6,17},{3,14},{2,10},{3,6},{6,3},{10,2},{-1,-1},{10,5},{10,10},{14,13}};
inline constexpr IconPoint link[]={{7,11},{13,5},{-1,-1},{5,13},{3,15},{5,17},{8,17},{11,14},{-1,-1},{9,6},{12,3},{15,3},{17,5},{15,7}};
inline constexpr std::span<const IconPoint> icon_path(uint32_t id) noexcept{
 switch(id){
 case VUI_ICON_LOGO:return logo;case VUI_ICON_HOME:return home;case VUI_ICON_MEDIA:return media;case VUI_ICON_EDIT:return edit;
 case VUI_ICON_MOTION:return motion;case VUI_ICON_COLOR:return color;case VUI_ICON_AUDIO:return audio;case VUI_ICON_EXPORT:return export_;
 case VUI_ICON_FOLDER:return folder;case VUI_ICON_SETTINGS:return settings;case VUI_ICON_GRID:return grid;case VUI_ICON_LIST:return list;
 case VUI_ICON_SEARCH:return search;case VUI_ICON_PLUS:return plus;case VUI_ICON_MORE:return more;case VUI_ICON_PLAY:return play;case VUI_ICON_PAUSE:return pause;
 case VUI_ICON_PREV:return prev;case VUI_ICON_NEXT:return next;case VUI_ICON_MONITOR:return monitor;case VUI_ICON_VOLUME:return volume;case VUI_ICON_EXPAND:return expand;
 case VUI_ICON_CHECK:return check;case VUI_ICON_CLOSE:return close;case VUI_ICON_MINIMIZE:return minimize;case VUI_ICON_MAXIMIZE:return maximize;case VUI_ICON_RESTORE:return restore;
 case VUI_ICON_CURSOR:return cursor;case VUI_ICON_RAZOR:return razor;case VUI_ICON_SNAP:return snap;case VUI_ICON_UNDO:return undo;case VUI_ICON_REDO:return redo;
 case VUI_ICON_EYE:return eye;case VUI_ICON_LOCK:return lock;case VUI_ICON_CHEVRON:return chevron;case VUI_ICON_SLIDERS:return sliders;case VUI_ICON_CLOCK:return clock;case VUI_ICON_LINK:return link;
 default:return {};
 }
}
}
