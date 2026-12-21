import {
  DEFINE_KINDS,
  DYNAMIC_KEY_BASE,
  DYNAMIC_VALUE_BASE,
  MAX_DYNAMIC_KEYS,
  MAX_DYNAMIC_VALUES,
  MAX_SHADOWS,
  OPS,
  PRIMITIVES,
  RING_DEFAULT_CAPACITY,
  RING_ENGINE_SURFACE,
  RING_HEADER_BYTES,
  RING_MAGIC,
  TAGS,
  VOCAB_VERSION,
  WIRE_VERSION,
} from "./vocabulary.js";
import {STATIC_KEYWORD_VALUES} from "./static-keyword-values.js";
import {STATIC_PROP_KEYS} from "./static-prop-keys.js";
import {hex} from "../source-format.js";

function cppStringArray(name: string, count: string, items: readonly string[]): string {
  const body = items.map((item) => `    ${JSON.stringify(item)},`).join("\n");

  return `static const char *const ${name}[] = {\n${body}\n};\n` + `static const unsigned ${count} =\n` + `        unsigned(sizeof(${name}) / sizeof(${name}[0]));`;
}

export function internedTableInc(): string {
  return `#define CREACT_RING_VOCAB_VERSION ${VOCAB_VERSION}
#define CREACT_RING_DYNAMIC_KEY_BASE ${DYNAMIC_KEY_BASE}u
#define CREACT_RING_DYNAMIC_VALUE_BASE ${DYNAMIC_VALUE_BASE}u
#define CREACT_RING_MAX_DYNAMIC_KEYS ${MAX_DYNAMIC_KEYS}u
#define CREACT_RING_MAX_DYNAMIC_VALUES ${MAX_DYNAMIC_VALUES}u

${cppStringArray("kStaticPropKeys", "kStaticPropKeyCount", STATIC_PROP_KEYS)}

${cppStringArray("kStaticKeywordValues", "kStaticKeywordValueCount", STATIC_KEYWORD_VALUES)}
`;
}

export function primitiveTypesInc(): string {
  const rows = PRIMITIVES.map((primitive) => `    {creact::PrimitiveType::${primitive.cpp}, ${JSON.stringify(primitive.name)}},`).join("\n");

  return `static constexpr struct {
    creact::PrimitiveType type;
    const char *name;
} kPrimitiveTags[] = {
${rows}
};
`;
}

function pascalMember(constant: string): string {
  const words = constant.split("_").slice(1);

  return words.map((word) => word.charAt(0) + word.slice(1).toLowerCase()).join("");
}

function cppEnum(name: string, members: readonly string[]): string {
  const body = members.map((member, index) => `            ${member} = ${index},`).join("\n");

  return `        enum class ${name} : uint8_t {\n${body}\n        };`;
}

function commandRingEnums(): string {
  return [
    cppEnum("Op", OPS.map(pascalMember)),
    cppEnum("Tag", TAGS.map(pascalMember)),
    cppEnum("DefineKind", DEFINE_KINDS.map(pascalMember)),
    cppEnum(
      "TypeId",
      PRIMITIVES.map((primitive) => primitive.cpp),
    ),
  ].join("\n\n");
}

function wireLayoutCpp(): string {
  return [
    `        inline constexpr uint32_t kMagic = ${hex(RING_MAGIC)}u;`,
    `        inline constexpr uint32_t kWireVersion = ${WIRE_VERSION}u;`,
    `        inline constexpr uint32_t kHeaderBytes = ${RING_HEADER_BYTES}u;`,
    `        inline constexpr uint32_t kDefaultCapacity = ${RING_DEFAULT_CAPACITY}u;`,
    `        inline constexpr uint32_t kDynamicKeyBase = ${DYNAMIC_KEY_BASE}u;`,
    `        inline constexpr uint32_t kMaxDynamicKeys = ${MAX_DYNAMIC_KEYS}u;`,
    `        inline constexpr uint32_t kDynamicValueBase = ${DYNAMIC_VALUE_BASE}u;`,
    `        inline constexpr uint32_t kMaxDynamicValues = ${MAX_DYNAMIC_VALUES}u;`,
  ].join("\n");
}

function cppConstantName(field: string): string {
  return `k${field.charAt(0).toUpperCase()}${field.slice(1)}`;
}

function engineSurfaceCpp(): string {
  const names = Object.entries(RING_ENGINE_SURFACE).map(([field, name]) => `            inline constexpr const char *${cppConstantName(field)} = ${JSON.stringify(name)};`);

  return `        namespace surface {\n${names.join("\n")}\n        }`;
}

export function wireLayoutHeader(): string {
  return `#ifndef CREACT_PROTOCOL_WIRE_LAYOUT_H
#define CREACT_PROTOCOL_WIRE_LAYOUT_H

#include <cstdint>

namespace creact {
    namespace ring {
${wireLayoutCpp()}

${commandRingEnums()}

${engineSurfaceCpp()}
    }
}

#endif
`;
}

export function styleLimitsInc(): string {
  return `#define CREACT_MAX_SHADOWS ${MAX_SHADOWS}
`;
}
