#ifndef header_size_computer_ALREADY_INCLUDED
#define header_size_computer_ALREADY_INCLUDED

#include <cstdint>
#include <sstream>
#include <string>

namespace RamUsageComputation {

typedef int* IntPointer;

template <typename T>
inline int64_t byteSizeOwnedThroughPointers(const T& object) {
  return object.byteSizeOwnedThroughPointers();
}

template <typename T>
int64_t byteSize(const T& object) {
  return sizeof(object) + byteSizeOwnedThroughPointers(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const std::string& object) {
  return object.capacity();
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const std::stringstream& object) {
  // TODO(tmilev): The capacity of a stream should be object.view().size()
  // but that does not compile as of Nov 2026 in a standard C++ setup.
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const std::string& object) {
  return sizeof(object) + object.capacity();
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const bool& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const bool& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const short int& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const short int& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const int& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const unsigned int& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const int64_t& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const int64_t& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const uint64_t& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const uint64_t& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const double& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const double& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const char& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const char& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const unsigned char& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const unsigned char& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSizeOwnedThroughPointers(const IntPointer& object) {
  (void) object;
  return 0;
}

template < >
inline int64_t byteSize(const int& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSize(const IntPointer& object) {
  return sizeof(object);
}

template < >
inline int64_t byteSize(const unsigned int& object) {
  return sizeof(object);
}
}

#endif // header_size_computer_ALREADY_INCLUDED
