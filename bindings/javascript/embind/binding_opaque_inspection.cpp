#include <emscripten/bind.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "dwg.h"
extern "C" {
char *bit_TV_to_utf8(const char *, BITCODE_RS);
}
#include "bits.h"
using emscripten::val;

static std::string class_text(const Dwg_Data *dwg, const char *raw) {
  if (!raw) return std::string("");
  if (dwg->header.from_version >= R_2007) {
    char *utf8 = bit_convert_TU((BITCODE_TU)raw);
    std::string out(utf8 ? utf8 : "");
    free(utf8);
    return out;
  }
  char *utf8 = bit_TV_to_utf8(raw, dwg->header.codepage);
  std::string out(utf8 ? utf8 : "");
  if (utf8 && utf8 != raw) free(utf8);
  return out;
}

static std::string hx(BITCODE_RLL h) {
  char b[32];
  snprintf(b, sizeof(b), "%llX", (unsigned long long)h);
  return b;
}

static std::string ref(BITCODE_H h) {
  return hx(h ? h->absolute_ref : 0);
}

static val opaque_objects(uintptr_t ptr) {
  auto *dwg = reinterpret_cast<Dwg_Data *>(ptr);
  val all = val::array();
  if (!dwg) return all;
  for (BITCODE_BL i = 0; i < dwg->num_objects; i++) {
    auto &o = dwg->object[i];
    if (o.fixedtype != DWG_TYPE_UNKNOWN_OBJ || o.supertype != DWG_SUPERTYPE_OBJECT
        || !o.tio.object)
      continue;
    val r = val::object();
    auto *common = o.tio.object;
    r.set("handle", hx(o.handle.value));
    r.set("type", std::string(o.dxfname ? o.dxfname : ""));
    r.set("index", i);
    r.set("classNumber", o.type);
    r.set("owner", ref(common->ownerhandle));
    r.set("extension", ref(common->xdicobjhandle));
    r.set("eedCount", common->num_eed);
    r.set("decodeError", o.xdtrace_decode_error);
    r.set("quarantined", bool(o.xdtrace_quarantined));
    r.set("objectAddress", (double)o.address);
    r.set("objectSize", o.size);
    r.set("bitsize", o.bitsize);
    r.set("rawBitCount", o.num_unknown_bits);
    r.set("commonSize", (double)o.common_size);
    r.set("handlePosition", (double)o.hdlpos);
    r.set("hasStrings", bool(o.has_strings));
    if (o.klass) {
      val c = val::object();
      c.set("appName", class_text(dwg, o.klass->appname));
      c.set("cppName", class_text(dwg, o.klass->cppname));
      c.set("dxfName", std::string(o.klass->dxfname ? o.klass->dxfname : ""));
      c.set("itemClassId", o.klass->item_class_id);
      r.set("class", c);
    }
    val reactors = val::array();
    for (BITCODE_BL j = 0; j < common->num_reactors; j++)
      reactors.call<void>("push", ref(common->reactors[j]));
    r.set("reactors", reactors);
    std::string raw;
    if (o.unknown_bits && o.num_unknown_bits <= 8 * 1024 * 1024) {
      for (size_t j = 0; j < (o.num_unknown_bits + 7) / 8; j++) {
        char b[3];
        snprintf(b, sizeof(b), "%02x", (unsigned char)o.unknown_bits[j]);
        raw += b;
      }
    }
    r.set("rawHex", raw);
    all.call<void>("push", r);
  }
  return all;
}

EMSCRIPTEN_BINDINGS(xdtrace_opaque_inspection) {
  emscripten::function("xdtrace_opaque_objects", &opaque_objects);
}
