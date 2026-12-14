// GPL-3.0-or-later. Typed VLO data and explicit ignored Tianzheng receipts.
#include <emscripten/bind.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "dwg.h"
extern "C" {
#include "bits.h"
}
#include "xdtrace-app-objects.h"
using emscripten::val;

static std::string hx(BITCODE_RLL h) {
  char b[32];
  snprintf(b, sizeof(b), "%llX", (unsigned long long)h);
  return b;
}

static std::string ref(BITCODE_H h) {
  return hx(h ? h->absolute_ref : 0);
}

static val app_objects(uintptr_t ptr) {
  Dwg_Data *dwg = reinterpret_cast<Dwg_Data *>(ptr);
  val all = val::array();
  if (!dwg) return all;
  for (BITCODE_BL i = 0; i < dwg->num_objects; i++) {
    auto &o = dwg->object[i];
    int kind = xdtrace_application_object(&o);
    if (!kind || !o.tio.object) continue;
    val r = val::object(), reactors = val::array();
    auto *common = o.tio.object;
    r.set("type", std::string(o.dxfname));
    r.set("handle", hx(o.handle.value));
    r.set("owner", ref(common->ownerhandle));
    r.set("extension", ref(common->xdicobjhandle));
    for (BITCODE_BL k = 0; k < common->num_reactors; k++)
      reactors.call<void>("push", ref(common->reactors[k]));
    r.set("reactors", reactors);
    r.set("eedCount", common->num_eed);
    r.set("disposition", std::string(kind == 1 ? "retained-data" : "ignored-tianzheng"));
    std::string raw;
    for (size_t k = 0; k < (o.num_unknown_bits + 7) / 8; k++) {
      char b[3];
      snprintf(b, sizeof(b), "%02x", (unsigned char)o.unknown_bits[k]);
      raw += b;
    }
    r.set("rawHex", raw);
    r.set("rawBitCount", o.num_unknown_bits);
    if (kind == 1) {
      Bit_Chain d = {0};
      d.chain = (unsigned char *)o.unknown_bits;
      d.size = (o.num_unknown_bits + 7) / 8;
      r.set("signature", (int32_t)bit_read_BL(&d));
      auto n = bit_read_BL(&d);
      r.set("length", n);
      r.set("flags", bit_read_BL(&d));
      std::string value;
      for (BITCODE_BL j = 0; j < n; j++) value += (char)bit_read_RC(&d);
      r.set("serializedValue", value);
    }
    all.call<void>("push", r);
  }
  return all;
}

EMSCRIPTEN_BINDINGS(xdtrace_app_objects) {
  emscripten::function("xdtrace_app_objects", &app_objects);
}
