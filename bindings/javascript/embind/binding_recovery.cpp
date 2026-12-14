// GPL-3.0-or-later. Bounded object-level recovery; no application execution.
#include <emscripten/bind.h>
#include <cstdio>
#include <string>
#include "dwg.h"
#include "dwg_api.h"
extern "C" {
extern int xdtrace_recover_objects;
}
using emscripten::val;

static std::string hexid(BITCODE_RLL h) {
  char b[32];
  snprintf(b, sizeof(b), "%llX", (unsigned long long)h);
  return b;
}

static val read_recovery(const std::string &file, bool recover) {
  auto *d = new Dwg_Data();
  xdtrace_recover_objects = recover ? 1 : 0;
  int status = dwg_read_file(file.c_str(), d);
  xdtrace_recover_objects = 0;
  val issues = val::array();
  int original = status;
  for (BITCODE_BL i = 0; i < d->num_objects; i++) {
    auto &o = d->object[i];
    if (!o.xdtrace_decode_error) continue;
    original |= o.xdtrace_decode_error;
    val r = val::object();
    r.set("index", i);
    r.set("handle", hexid(o.handle.value));
    r.set("type", std::string(o.dxfname ? o.dxfname : ""));
    r.set("fixedType", (int)o.fixedtype);
    r.set("entity", o.supertype == DWG_SUPERTYPE_ENTITY);
    r.set("error", o.xdtrace_decode_error);
    r.set("quarantined", bool(o.xdtrace_quarantined));
    r.set("size", o.size);
    BITCODE_H owner = NULL;
    if (o.supertype == DWG_SUPERTYPE_ENTITY && o.tio.entity)
      owner = o.tio.entity->ownerhandle;
    if (o.supertype == DWG_SUPERTYPE_OBJECT && o.tio.object)
      owner = o.tio.object->ownerhandle;
    r.set("owner", hexid(owner ? owner->absolute_ref : 0));
    issues.call<void>("push", r);
  }
  for (BITCODE_BL i = 0; i < d->num_object_refs; i++) {
    if (d->object_ref[i])
      d->object_ref[i]->obj = dwg_resolve_handle(d, d->object_ref[i]->absolute_ref);
  }
  d->dirty_refs = 0;
  val result = val::object();
  result.set("data", reinterpret_cast<uintptr_t>(d));
  result.set("error", status);
  result.set("originalError", original);
  result.set("issues", issues);
  return result;
}

EMSCRIPTEN_BINDINGS(xdtrace_recovery) {
  emscripten::function("xdtrace_read_file", &read_recovery);
}
