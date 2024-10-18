#ifndef PROPERTY_MAP_H
#define PROPERTY_MAP_H

#include <map>
#include <string>
#include <vector>
#include "PropertyValueTable.h"

    struct Property {
    std::string name;
    bool writable;
    uint32_t value;
    std::string value_readable;
    std::vector<uint32_t> possible_values;
    std::vector<std::string> possible_values_readable;
    uint32_t step;

    Property(void) {
        name = "";
        writable = false;
        value = 0;
        value_readable = "";
    }
};

template <typename T>
void copyPropertyValueEntryToProperty(Property& prop, const cli::PropertyValueEntry<T>& entry, uint32_t step) {
    prop.name = entry.name;
    prop.writable = entry.writable;
    prop.value = static_cast<std::uint32_t>(entry.value);
    for (const auto& value : entry.possible_values) {
        prop.possible_values.push_back(static_cast<std::uint32_t>(value));
    }
    prop.possible_values_readable = entry.possible_values_readable;
    prop.step = step;
}

//std::vector<std::uint32_t> parse(unsigned char const* buf, std::uint32_t nval);

class PropertyValueTable {
public:
    PropertyValueTable(void);
    ~PropertyValueTable(void);

private:
    std::map<std::string, Property> properties_;
};

#endif // PROPERTY_MAP_H
