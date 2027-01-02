// The race display's places: "Reset all" can be undone (gt5_hud_layout.cpp). Settings are a map here.
#define GT5_HUDLAY_TEST 1
#include <map>
#include <string>
#include <cstring>
#include <cstdio>
#include <functional>
static std::map<std::string,std::string> S; static std::map<std::string,void(*)(const char*,const char*,const char*,void*)> C;
extern "C" size_t gt5_setting_str(const char* k,char* b,size_t n){ std::string v=S[k]; snprintf(b,n,"%s",v.c_str()); return v.size(); }
extern "C" int gt5_setting_set(const char* k,const char* v){ std::string o=S[k]; S[k]=v; if(C.count(k)&&o!=v) C[k](k,o.c_str(),v,nullptr); return 1; }
extern "C" void gt5_settings_on_change(const char* k,void(*f)(const char*,const char*,const char*,void*),void*){ C[k]=f; }
#include "gt5_hud_layout.cpp"
static int bad; static void is(const char* w,const std::string& a,const std::string& b){ if(a!=b){bad++;printf("WRONG %s: \"%s\" wanted \"%s\"\n",w,a.c_str(),b.c_str());} }
int main(){
  const std::string L="position:220,39,100,100;drivers:-1488,115,100,100;map:0,0,50,100";
  S["GT5_HUD_LAYOUT"]=L; gt5_hudlay_start();
  is("nothing to undo",std::to_string(gt5_hudlay_can_undo()),"0");
  gt5_hudlay_undo(); is("undo without anything",S["GT5_HUD_LAYOUT"],L);
  gt5_hudlay_reset(-1); is("reset all",S["GT5_HUD_LAYOUT"],""); is("kept",S["GT5_HUD_LAYOUT_WAS"],L); is("can",std::to_string(gt5_hudlay_can_undo()),"1");
  gt5_hudlay_reset(-1); is("reset twice keeps it",S["GT5_HUD_LAYOUT_WAS"],L);
  int i=gt5_hudlay_find("map"); Gt5HudEdit e; gt5_hudlay_get(i,&e); is("plain again",std::to_string(gt5_hudlay_is_plain(&e)),"1");
  e.dx=7; gt5_hudlay_edit(i,&e); std::string one=S["GT5_HUD_LAYOUT"];
  gt5_hudlay_undo(); is("back",S["GT5_HUD_LAYOUT"],L); gt5_hudlay_get(gt5_hudlay_find("position"),&e); is("drawn there",std::to_string(e.dx)+","+std::to_string(e.dy),"220,39");
  gt5_hudlay_get(i,&e); is("map's size",std::to_string(e.size),"50");
  is("what was placed since is kept",S["GT5_HUD_LAYOUT_WAS"],one); gt5_hudlay_undo(); is("and forth",S["GT5_HUD_LAYOUT"],one);
  gt5_hudlay_reset(i); is("one piece leaves the kept one",S["GT5_HUD_LAYOUT_WAS"],L);
  printf("%d wrong\n",bad); return bad; }
