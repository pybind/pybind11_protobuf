// IWYU pragma: private, include "pybind11_protobuf/native_proto_caster.h"

#ifndef PYBIND11_PROTOBUF_PROTO_CAST_UTIL_H_
#define PYBIND11_PROTOBUF_PROTO_CAST_UTIL_H_

#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>

#include <memory>
#include <string>

#include "absl/strings/string_view.h"
#include "absl/types/optional.h"
#include "google/protobuf/descriptor.h"
#include "google/protobuf/message.h"

// PYBIND11_PROTOBUF_ASSUME_FULL_ABI_COMPATIBILITY can be defined by users
// certain about ABI compatibility between all Python extensions in their
// environment using protobufs. If defined, passing protos from Python to C++
// may skip serialization/deserialization.
// Assuming full ABI compatibility means (roughly) that the following are
// compatible between all involved Python extensions:
// * Protobuf library versions.
// * Compiler/linker & compiler/linker options.
// #define PYBIND11_PROTOBUF_ASSUME_FULL_ABI_COMPATIBILITY

#if defined(__GNUC__)
#define PYBIND11_PROTOBUF_DEFAULT_VISIBILITY \
  __attribute__((visibility("default")))
#else
#define PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
#endif

namespace pybind11_protobuf {

// Strips ".proto" or ".protodevel" from the end of a filename.
// Similar to
// https://github.com/protocolbuffers/protobuf/blob/b375d010bf57a6d673125330ec47f6e6a7e03f5c/src/google/protobuf/compiler/code_generator.cc#L129-L136
// which is not public, unfortunately. Providing a public function here until
// that situation changes.
std::string StripProtoSuffixFromDescriptorFileName(absl::string_view filename);

// Returns the Python module name expected for a given .proto filename.
// Similar to
// https://github.com/protocolbuffers/protobuf/blob/b375d010bf57a6d673125330ec47f6e6a7e03f5c/src/google/protobuf/compiler/python/helpers.cc#L31-L35
// which is not public, unfortunately. Providing a public function here until
// that situation changes.
std::string InferPythonModuleNameFromDescriptorFileName(
    absl::string_view filename);

// Simple helper. Caller has to ensure that the py_bytes argument outlives the
// returned string_view.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
absl::string_view PyBytesAsStringView(pybind11::bytes py_bytes);

// Initialize internal proto cast dependencies, which includes importing
// various protobuf-related modules.
void InitializePybindProtoCastUtil();

// Imports a module pertaining to a given ::google::protobuf::Descriptor, if possible.
void ImportProtoDescriptorModule(const ::google::protobuf::Descriptor *);

// Returns a ::google::protobuf::Message* from a cpp_fast_proto, if backed by C++.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
const ::google::protobuf::Message *PyProtoGetCppMessagePointer(pybind11::handle src);

// Returns the protocol buffer's py_proto.DESCRIPTOR.full_name attribute.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
absl::optional<std::string> PyProtoDescriptorFullName(
    pybind11::handle py_proto);

// Returns true if py_proto full name matches descriptor full name.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
bool PyProtoHasMatchingFullName(pybind11::handle py_proto,
                                const ::google::protobuf::Descriptor *descriptor);

// Caller should enforce any type identity that is required.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
pybind11::bytes PyProtoSerializePartialToString(pybind11::handle py_proto,
                                                bool raise_if_error);

// Allocates a C++ protocol buffer for a given name.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
std::unique_ptr<::google::protobuf::Message> AllocateCProtoFromPythonSymbolDatabase(
    pybind11::handle src, const std::string &full_name);

// Serialize the py_proto and deserialize it into the provided message.
// Caller should enforce any type identity that is required.
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
void CProtoCopyToPyProto(::google::protobuf::Message *message, pybind11::handle py_proto);

// Returns a handle to a python protobuf suitably
PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
pybind11::handle GenericFastCppProtoCast(::google::protobuf::Message *src,
                                         pybind11::return_value_policy policy,
                                         pybind11::handle parent,
                                         bool is_const);

PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
pybind11::handle GenericPyProtoCast(::google::protobuf::Message *src,
                                    pybind11::return_value_policy policy,
                                    pybind11::handle parent, bool is_const);

PYBIND11_PROTOBUF_DEFAULT_VISIBILITY
pybind11::handle GenericProtoCast(::google::protobuf::Message *src,
                                  pybind11::return_value_policy policy,
                                  pybind11::handle parent, bool is_const);

}  // namespace pybind11_protobuf

#endif  // PYBIND11_PROTOBUF_PROTO_CAST_UTIL_H_
