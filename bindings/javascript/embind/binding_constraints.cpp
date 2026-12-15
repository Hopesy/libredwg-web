// XDTrace: retain decoded R2004/R2007 constraint graphs for saved-geometry inspection.
// GPL-3.0-or-later, same license as the pinned decoder. No constraint solver.
#include <emscripten/bind.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "dwg.h"
#include "bits.h"
using emscripten::val;

static std::string hex_handle(BITCODE_RLL handle) {
  char text[32];
  snprintf(text, sizeof(text), "%llX", (unsigned long long)handle);
  return text;
}

static std::string ref_handle(BITCODE_H ref) {
  return hex_handle(ref ? ref->absolute_ref : 0);
}

static val point(const BITCODE_3BD &p) {
  val a = val::array();
  a.call<void>("push", p.x);
  a.call<void>("push", p.y);
  a.call<void>("push", p.z);
  return a;
}

static val constraint_groups(uintptr_t ptr) {
  Dwg_Data *dwg = reinterpret_cast<Dwg_Data *>(ptr);
  val groups = val::array();
  if (!dwg) return groups;
  for (BITCODE_BL i = 0; i < dwg->num_objects; i++) {
    Dwg_Object &o = dwg->object[i];
    if (o.fixedtype != DWG_TYPE_ASSOC2DCONSTRAINTGROUP
        || o.supertype != DWG_SUPERTYPE_OBJECT
        || !o.tio.object || !o.tio.object->tio.ASSOC2DCONSTRAINTGROUP)
      continue;
    const auto *g = o.tio.object->tio.ASSOC2DCONSTRAINTGROUP;
    val record = val::object(), nodes = val::array(), actions = val::array(), plane = val::array();
    record.set("handle", hex_handle(o.handle.value));
    record.set("owner", ref_handle(o.tio.object->ownerhandle));
    record.set("version", g->version);
    record.set("geometryStatus", g->geometry_status);
    record.set("owningNetwork", ref_handle(g->owningnetwork));
    record.set("actionBody", ref_handle(g->actionbody));
    record.set("classVersion", g->class_version);
    record.set("actionIndex", g->action_index);
    record.set("maxDependencyIndex", g->max_assoc_dep_index);
    record.set("maxNodeId", g->next_node_id);
    record.set("decodeError", o.xdtrace_decode_error);
    for (int j = 0; j < 3; j++) plane.call<void>("push", point(g->workplane[j]));
    record.set("workplane", plane);
    if (g->actions) {
      for (BITCODE_BL j = 0; j < g->num_actions; j++) {
        val action = val::object();
        auto *object = dwg_ref_object(dwg, g->actions[j]);
        action.set("handle", ref_handle(g->actions[j]));
        action.set("type", std::string(object && object->name ? object->name : ""));
        actions.call<void>("push", action);
      }
    }
    if (!o.xdtrace_decode_error && g->nodes) {
      for (BITCODE_BL j = 0; j < g->num_nodes; j++) {
        const auto &n = g->nodes[j];
        val node = val::object(), connections = val::array();
        char *name = dwg->header.from_version < R_2007
                         ? (n.classname ? strdup(n.classname) : nullptr)
                         : bit_convert_TU((BITCODE_TU)n.classname);
        node.set("type", std::string(name ? name : ""));
        free(name);
        node.set("id", n.nodeid);
        node.set("status", n.status);
        if (n.connections) {
          for (BITCODE_BL k = 0; k < n.num_connections; k++)
            connections.call<void>("push", n.connections[k]);
        }
        node.set("connections", connections);
        if (n.kind == 1 || n.kind == 5) {
          node.set("ownerId", n.ownerid);
          node.set("implied", bool(n.is_implied));
          node.set("active", bool(n.is_active));
          if (n.kind == 5) node.set("datumLineId", n.datum_line_id);
        } else if (n.kind == 2 || n.kind == 3 || n.kind == 4 || n.kind == 6) {
          node.set("dependency", ref_handle(n.geom_dep));
          node.set("geometryNodeId", n.geom_nodeid);
          if (n.kind == 2) {
            node.set("pointType", n.point_type);
            node.set("pointIndex", n.point_idx);
            node.set("curveId", n.curve_id);
          } else if (n.kind == 3) {
            node.set("point", point(n.point));
            node.set("direction", point(n.direction));
            node.set("ray", bool(n.is_ray));
            node.set("start", point(n.start_pt));
            node.set("end", point(n.end_pt));
          } else if (n.kind == 6) {
            node.set("point", point(n.point));
            node.set("direction", point(n.direction));
          } else {
            node.set("center", point(n.center));
            node.set("normal", point(n.normal));
            node.set("refDir", point(n.ref_dir));
            node.set("radius", n.radius);
            node.set("startParam", n.start_param);
            node.set("endParam", n.end_param);
          }
        }
        nodes.call<void>("push", node);
      }
    }
    // Retain the complete native object payload in addition to typed nodes.
    std::string raw;
    if (o.unknown_bits && o.num_unknown_bits <= 8 * 1024 * 1024) {
      for (size_t j = 0; j < (o.num_unknown_bits + 7) / 8; j++) {
        char b[3];
        snprintf(b, sizeof(b), "%02x", (unsigned char)o.unknown_bits[j]);
        raw += b;
      }
    }
    record.set("rawBitCount", o.num_unknown_bits);
    record.set("rawHex", raw);
    record.set("nodes", nodes);
    record.set("actions", actions);
    groups.call<void>("push", record);
  }
  return groups;
}

EMSCRIPTEN_BINDINGS(xdtrace_constraints) {
  emscripten::function("xdtrace_constraint_groups", &constraint_groups);
}
