// Lua scripting with FCEUX- and Mesen-style APIs. Lua 5.4 is compiled into this file.
#include "nes.h"      // C++ headers must precede Lua, whose macros (next, ...) break them
#include "lua_host.h"
#include <cstring>
#define MAKE_LIB
#include "third_party/lua/onelua.c"

namespace luah {
static lua_State* L = nullptr;
static uint32_t ov[256 * 240];   // overlay, 0xTTRRGGBB; T = transparency, 0xFF000000 = empty
static std::string msg;
static const int G[64] = {000,022202,055000,057575,036736,051245,025256,022000,012221,042224,052500,002720,000024,000700,000002,011244,
 075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,002020,002024,012421,007070,042124,071202,
 025743,025755,065656,034443,065556,074747,074744,034553,055755,072227,011152,055655,044447,057755,065555,025552,
 065644,025563,065655,034216,072222,055557,055552,055775,055255,055222,071247,064446,044211,031113,025000,000007};
static void px(int x, int y, uint32_t c) { if (x >= 0 && x < 256 && y >= 0 && y < 240 && (c >> 24) != 255) ov[y * 256 + x] = c; }
static int I(lua_State* s, int n) { return (int)luaL_checknumber(s, n); }
static uint32_t U(lua_State* s, int n) { return (uint32_t)(int64_t)luaL_checknumber(s, n); }
static int peek(lua_State* s) { lua_pushinteger(s, nes::cpuPeek(I(s, 1) & 0xffff) & 0xff); return 1; }
static int poke(lua_State* s) { nes::cpuPoke(I(s, 1) & 0xffff, I(s, 2) & 0xff); return 0; }
static int regs(lua_State* s) { auto r = nes::cpuRegs(); long long v[6] = {r.A, r.X, r.Y, r.sp, r.pc, r.p}; for (auto x : v) lua_pushinteger(s, x); return 6; }
static int joy(lua_State* s) { lua_pushinteger(s, I(s, 1) == 2 ? nes::keys2 : nes::keys); return 1; }
static int setjoy(lua_State* s) { (I(s, 1) == 2 ? nes::keys2 : nes::keys) = I(s, 2); return 0; }
static int pix(lua_State* s) { px(I(s, 1), I(s, 2), U(s, 3)); return 0; }
static int text(lua_State* s) {
    int x = I(s, 1), y = I(s, 2), cx = x; const char* t = luaL_checkstring(s, 3); uint32_t fg = U(s, 4), bg = U(s, 5);
    for (; *t; t++) { if (*t == '\n') { cx = x; y += 7; continue; }
        int c = (unsigned char)*t; if (c >= 'a' && c <= 'z') c -= 32; int g = c >= 32 && c < 96 ? G[c - 32] : G[31];
        for (int r = -1; r < 6; r++) for (int k = 0; k < 4; k++) { bool on = r >= 0 && r < 5 && k < 3 && (g >> (14 - r * 3 - k) & 1); px(cx + k, y + r, on ? fg : bg); }
        cx += 4; }
    return 0; }
static int logf_(lua_State* s) { msg = luaL_checkstring(s, 1); return 0; }
static int save(lua_State* s) { auto d = nes::saveState(); lua_pushlstring(s, (const char*)d.data(), d.size()); return 1; }
static int load_(lua_State* s) { size_t n; const char* d = luaL_checklstring(s, 1, &n); std::string e; if (!nes::loadState((const uint8_t*)d, n, e)) return luaL_error(s, "%s", e.c_str()); return 0; }
static int reset(lua_State*) { nes::softReset(); return 0; }
static int pause_(lua_State* s) { nes::paused = lua_toboolean(s, 1); return 0; }

static const char* PRELUDE = R"LUA(
local n = _n; _n = nil
os.execute, os.exit, io.popen, package.loadlib = nil, nil, nil, nil
package.cpath = ""
unpack, loadstring, math.pow = table.unpack, load, function(a,b) return a^b end
local floor = math.floor
local function int(v) return floor(v) end
bit = {band=function(a,...) for _,b in ipairs{...} do a=a&int(b) end return int(a) end,
  bor=function(a,...) for _,b in ipairs{...} do a=a|int(b) end return int(a) end,
  bxor=function(a,...) for _,b in ipairs{...} do a=a~int(b) end return int(a) end,
  bnot=function(a) return ~int(a) end, lshift=function(a,b) return (int(a)<<b)&0xffffffff end,
  rshift=function(a,b) return (int(a)&0xffffffff)>>b end}
AND, OR, XOR = bit.band, bit.bor, bit.bxor
local frames, before, after, atexit, events = 0, nil, nil, nil, {}
local function s8(v) return v>127 and v-256 or v end
local function s16(v) return v>32767 and v-65536 or v end
local function rd(a) return n.peek(int(a)) end
local function rd16(a,hi) return rd(a) + 256*rd(hi or a+1) end
local function wr(a,v) n.poke(int(a), int(v)) end

-- colours become 0xTTRRGGBB (T = transparency)
local named = {white=0xFFFFFF, black=0, red=0xFF0000, green=0x00FF00, blue=0x0000FF, yellow=0xFFFF00,
  orange=0xFF8000, purple=0x800080, gray=0x808080, grey=0x808080, cyan=0x00FFFF, magenta=0xFF00FF}
local CLEAR = 0xFF000000
local function fc(c, d) -- FCEUX: name, "#RRGGBB[AA]", 0xRRGGBBAA or {r,g,b,a}
  if c == nil then return d end
  if type(c) == "string" then
    if c == "clear" then return CLEAR end
    if named[c:lower()] then return named[c:lower()] end
    local h = c:match("^#(%x+)$") assert(h and (#h==6 or #h==8), "unknown colour "..c)
    return ((255-tonumber(h:sub(7,8)~="" and h:sub(7,8) or "FF",16))<<24) | tonumber(h:sub(1,6),16)
  end
  if type(c) == "table" then return ((255-(c[4] or c.a or 255))<<24) | ((c[1] or c.r)<<16) | ((c[2] or c.g)<<8) | (c[3] or c.b) end
  c = int(c) & 0xffffffff
  return ((255-(c&255))<<24) | (c>>8)
end
local function rect(x,y,w,h,line,fill)
  for j=0,h-1 do for i=0,w-1 do
    local edge = i==0 or j==0 or i==w-1 or j==h-1
    n.pix(x+i, y+j, edge and line or fill)
  end end
end
local function line(x,y,x2,y2,c)
  x,y,x2,y2 = int(x),int(y),int(x2),int(y2)
  local m = math.min(math.max(math.abs(x2-x), math.abs(y2-y)), 1024)
  for i=0,m do local t = m==0 and 0 or i/m n.pix(floor(x+(x2-x)*t+.5), floor(y+(y2-y)*t+.5), c) end
end

local names = {"A","B","select","start","up","down","left","right"}
local function getpad(p, lower)
  local v, t = n.joy(p), {}
  for i,k in ipairs(names) do t[lower and k:lower() or k] = v & (1<<(i-1)) ~= 0 end
  return t
end
local function setpad(p, t)
  local v = n.joy(p)
  for i,k in ipairs(names) do
    local s = t[k]; if s == nil then s = t[k:lower()] end
    local b = 1<<(i-1)
    if s == true then v = v|b elseif s == false then v = v&~b elseif s ~= nil then v = v~b end
  end
  n.setjoy(p, v)
end

function print(...) local t = {} for i=1,select("#",...) do t[i]=tostring((select(i,...))) end n.log(table.concat(t," ")) end

-- FCEUX
memory = {readbyte=rd, readbyteunsigned=rd, readbytesigned=function(a) return s8(rd(a)) end,
  readword=rd16, readwordunsigned=rd16, readwordsigned=function(a,h) return s16(rd16(a,h)) end,
  writebyte=wr,
  readbyterange=function(a,len) local t={} for i=0,len-1 do t[#t+1]=string.char(rd(a+i)) end return table.concat(t) end,
  getregister=function(r) local a,x,y,s,pc,p = n.regs() return ({a=a,x=x,y=y,s=s,pc=pc,p=p})[r:lower()] end}
joypad = {get=function(p) return getpad(p) end, set=setpad, write=setpad, read=function(p) return getpad(p) end}
gui = {pixel=function(x,y,c) n.pix(int(x),int(y),fc(c,0xFFFFFF)) end,
  line=function(x,y,a,b,c) line(x,y,a,b,fc(c,0xFFFFFF)) end,
  box=function(x,y,a,b,fill,out) x,y,a,b = int(x),int(y),int(a),int(b)
    rect(math.min(x,a), math.min(y,b), math.abs(a-x)+1, math.abs(b-y)+1, fc(out,0xFFFFFF), fc(fill,CLEAR)) end,
  text=function(x,y,s,c,bg) n.text(int(x),int(y),tostring(s),fc(c,0xFFFFFF),fc(bg,0)) end,
  register=function(f) after = f end}
gui.rect, gui.drawbox, gui.drawrect, gui.drawtext, gui.drawline, gui.drawpixel =
  gui.box, gui.box, gui.box, gui.text, gui.line, gui.pixel
savestate = {create=function() return {} end, object=function() return {} end,
  save=function(s) s.data = n.save() end, load=function(s) if s.data then n.load(s.data) end end}
emu = {frameadvance=function() coroutine.yield() end, framecount=function() return frames end,
  softreset=n.reset, pause=function() n.pause(true) end, unpause=function() n.pause(false) end,
  message=print, print=print, registerbefore=function(f) before=f end,
  registerafter=function(f) after=f end, registerexit=function(f) atexit=f end}
FCEU = emu

-- Mesen
emu.eventType = {startFrame="startFrame", endFrame="endFrame", inputPolled="inputPolled", scriptEnded="scriptEnded"}
emu.memType = setmetatable({nesMemory=1, nesDebug=1, cpu=1, cpuDebug=1, nesInternalRam=1},
  {__index=function(_,k) error("memory type not supported: "..k, 2) end})
function emu.read(a,_,signed) local v = rd(a) return signed and s8(v) or v end
function emu.readWord(a,_,signed) local v = rd16(a) return signed and s16(v) or v end
function emu.write(a,v) wr(a,v) end
function emu.writeWord(a,v) wr(a,v&255) wr(a+1,(v>>8)&255) end
emu.read16, emu.write16 = emu.readWord, emu.writeWord
local function mc(c,d) return c and (int(c)&0xffffffff) or d end
function emu.drawPixel(x,y,c) n.pix(int(x),int(y),mc(c)) end
function emu.drawLine(x,y,a,b,c) line(x,y,a,b,mc(c,0xFFFFFF)) end
function emu.drawRectangle(x,y,w,h,c,fill) c = mc(c,0xFFFFFF) rect(int(x),int(y),int(w),int(h),c, fill and c or CLEAR) end
function emu.drawString(x,y,s,c,bg) n.text(int(x),int(y),tostring(s),mc(c,0xFFFFFF),mc(bg,CLEAR)) end
function emu.addEventCallback(f,e) assert(emu.eventType[e], "event not supported") events[#events+1]={f=f,e=e} return #events end
function emu.removeEventCallback(id) if events[id] then events[id].e = nil end end
function emu.getInput(p) return getpad((p or 0)+1, true) end
function emu.setInput(a,b) if type(a)=="table" then setpad((b or 0)+1,a) else setpad(a+1,b) end end
function emu.getState() local a,x,y,s,pc,p = n.regs()
  return {["cpu.a"]=a,["cpu.x"]=x,["cpu.y"]=y,["cpu.sp"]=s,["cpu.pc"]=pc,["cpu.ps"]=p,
    ["ppu.frameCount"]=frames,["frameCount"]=frames} end
emu.log = print
function emu.displayMessage(c,t) print(c..": "..t) end
emu.reset, emu.createSavestate, emu.loadSavestate = n.reset, n.save, n.load
emu.breakExecution, emu.resume = emu.pause, emu.unpause

local function fire(e) for _,c in ipairs(events) do if c.e==e then c.f() end end end
return function(phase)
  if phase=="before" then if before then before() end fire("startFrame") fire("inputPolled")
  elseif phase=="after" then frames=frames+1 if after then after() end fire("endFrame")
  else if atexit then atexit() end fire("scriptEnded") end
end
)LUA";

static lua_State* co = nullptr;
static int dispatch = LUA_NOREF;
static void hook(lua_State* s, lua_Debug*) { luaL_error(s, "script ran too long without emu.frameadvance()"); }
static void guard(lua_State* s) { lua_sethook(s, hook, LUA_MASKCOUNT, 20000000); }
static void kill() { if (L) lua_close(L); L = co = nullptr; }
static void fail(lua_State* s) { const char* e = lua_tostring(s, -1); msg = std::string("Lua error: ") + (e ? e : "?"); kill(); }
static void call(const char* phase) { if (!L) return; guard(L); lua_rawgeti(L, LUA_REGISTRYINDEX, dispatch); lua_pushstring(L, phase); if (lua_pcall(L, 1, 0, 0)) fail(L); }
static void resume() { if (!co) return; guard(co); int nr = 0, r = lua_resume(co, L, 0, &nr); if (r == LUA_YIELD) lua_pop(co, nr); else if (r == LUA_OK) co = nullptr; else fail(co); }

bool load(const std::string& src, const std::string& name) {
    stop(); msg.clear(); L = luaL_newstate(); luaL_openlibs(L);
    static const luaL_Reg fn[] = {{"peek", peek}, {"poke", poke}, {"regs", regs}, {"joy", joy}, {"setjoy", setjoy}, {"pix", pix}, {"text", text}, {"log", logf_}, {"save", save}, {"load", load_}, {"reset", reset}, {"pause", pause_}, {nullptr, nullptr}};
    luaL_newlib(L, fn); lua_setglobal(L, "_n");
    if (luaL_dostring(L, PRELUDE)) { fail(L); return false; }
    dispatch = luaL_ref(L, LUA_REGISTRYINDEX);
    co = lua_newthread(L); luaL_ref(L, LUA_REGISTRYINDEX);
    if (luaL_loadbuffer(co, src.data(), src.size(), ("@" + name).c_str())) { fail(co); return false; }
    for (auto& p : ov) p = 0xff000000u;
    return true;   // the script starts at the next frame
}
void stop() { if (L) { call("exit"); kill(); } }
void beforeFrame() { if (!L) return; for (auto& p : ov) p = 0xff000000u; resume(); call("before"); }
void afterFrame() {
    if (!L) return; call("after"); if (!L) return;
    for (int i = 0; i < 256 * 240; i++) { uint32_t c = ov[i]; int a = 255 - (c >> 24); if (!a) continue;
        uint32_t d = nes::fb[i], out = 0xff000000u;
        for (int k = 0; k < 3; k++) { int s = c >> (16 - k * 8) & 255, b = d >> (k * 8) & 255; out |= (uint32_t)((s * a + b * (255 - a)) / 255) << (k * 8); }
        nes::fb[i] = out; }
}
std::string message() { std::string m; m.swap(msg); return m; }
}
