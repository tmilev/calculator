#ifndef header_general_maps_ALREADY_INCLUDED
#define header_general_maps_ALREADY_INCLUDED

#include "general_list_references.h"
#include "general_lists.h"

// A key-value container (map) that preserves the order of
// insertion of the input keys.
template <
  class ListType,
  class Key,
  class Value,
  unsigned int keyHashFunction(const Key&) = Key::hashFunction
>
class MapTemplate {
public:
  HashedList<Key, keyHashFunction> keys;
  ListType values;
  unsigned int hashFunction() const {
    unsigned int result = 0;
    for (int i = 0; i < this->keys.size; i ++) {
      result +=
      keyHashFunction(this->keys[i]) *
      HashFunctions::hashFunction(this->values[i]);
    }
    return result;
  }
  int getIndex(const Key& input) const {
    return this->keys.getIndex(input);
  }
  int getIndexNoFail(const Key& input) const {
    return this->keys.getIndexNoFail(input);
  }
  bool contains(const Key& inputKey) const {
    return this->getIndex(inputKey) != - 1;
  }
  void removeKey(const Key& inputKey) {
    int index = this->keys.getIndex(inputKey);
    if (index == - 1) {
      return;
    }
    this->removeIndex(index);
  }
  // Removes the key-value pair at position index.
  void removeIndex(int index) {
    this->keys.removeIndexSwapWithLast(index);
    this->values.removeIndexSwapWithLast(index);
  }
  const Value& getValueNoFail(const Key& input) const {
    return this->getValueNoFailNonConst(input);
  }
  Value& getValueNoFailNonConst(const Key& input) const {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      fatalCrash(
        "Map does not contain key at a place where that is not allowed. "
      );
    }
    return this->values[index];
  }
  Value getValue(const Key& input, const Value& resultIfMissing) const {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      return resultIfMissing;
    }
    return this->values[index];
  }
  Value& getValueCreateEmpty(const Key& input) {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      Value empty;
      index = this->keys.size;
      this->keys.addOnTop(input);
      this->values.addOnTop(empty);
    }
    Value& result = this->values[index];
    return result;
  }
  // Returns a value with a given key, or,
  // if the map doesn't have the key, writes
  // the given initial value into the map
  // and then returns it.
  Value& getValueCreate(const Key& input, const Value& initialValue) {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      index = this->keys.size;
      this->keys.addOnTop(input);
      this->values.addOnTop(initialValue);
    }
    return this->values[index];
  }
  Value& getValueCreateNoInitialization(const Key& input) {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      index = this->keys.size;
      this->keys.addOnTop(input);
      this->values.setSize(this->values.size + 1);
    }
    return this->values[index];
  }
  Value* getValuePointer(const Key& input) {
    int index = this->keys.getIndex(input);
    if (index == - 1) {
      return nullptr;
    }
    return this->values[index];
  }
  void setKeyValue(const Key& inputKey, const Value& inputValue) {
    if (this->contains(inputKey)) {
      this->values[this->keys.getIndex(inputKey)] = inputValue;
      return;
    }
    this->values.addOnTop(inputValue);
    this->keys.addOnTop(inputKey);
  }
  void setExpectedSize(int expectedSize) {
    this->keys.setExpectedSize(expectedSize);
    this->values.setExpectedSize(expectedSize);
  }
  void clear() {
    this->keys.clear();
    this->values.setSize(0);
  }
  int size() const {
    return this->values.size;
  }
  std::string toStringHtml() const {
    std::stringstream out;
    out << "{";
    for (int i = 0; i < this->size(); i ++) {
      out << "\"" << this->keys[i] << "\":\"" << this->values[i] << "\"";
      if (i != this->size() - 1) {
        out << ", ";
      }
    }
    out << "}";
    return out.str();
  }
  // Fetches a value with a given key.
  // If not present, creates an empty object with the given key.
  // If you need to use object lookup with a const function, use
  // function:
  //
  // getValueNoFail() const
  //
  // instead (this function will crash if the object's not there).
  inline Value& operator[](const Key& key) {
    return this->getValueCreateNoInitialization(key);
  }
  bool operator==(
    const MapTemplate<ListType, Key, Value, keyHashFunction>& other
  ) const {
    if (this->size() != other.size()) {
      return false;
    }
    for (int i = 0; i < this->size(); i ++) {
      const Key& key = this->keys[i];
      int otherIndex = other.getIndex(key);
      if (otherIndex == - 1) {
        return false;
      }
      if (!(this->values[i] == other.values[otherIndex])) {
        return false;
      }
    }
    return true;
  }
  int64_t byteSizeOwnedThroughPointers() const {
    return
    this->keys.byteSizeOwnedThroughPointers() +
    this->values.byteSizeOwnedThroughPointers();
  }
};

// using C++ 11, not sure if that is a good idea:
// In case this does not compile, please see the commented code below.
template <
  class key,
  class value,
  unsigned int hashFunction(const key&) = HashFunctions::hashFunction<key>
>
using MapReferences =
MapTemplate<ListReferences<value>, key, value, hashFunction>;
template <
  class key,
  class value,
  unsigned int hashFunction(const key&) = HashFunctions::hashFunction<key>
>
using MapList =
MapTemplate<List<value>, key, value, hashFunction>;
#endif // header_general_maps_ALREADY_INCLUDED
