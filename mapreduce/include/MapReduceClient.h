#pragma once
#include <utility>
#include <vector>

// Distinct input, intermediate and output types catch mixing of pipeline stages.
template<int Stage> struct OrderedKey {
    virtual ~OrderedKey() = default;
    virtual bool operator<(const OrderedKey& rhs) const = 0;
};

template<int Stage> struct RecordValue {
    virtual ~RecordValue() = default;
};

using K1 = OrderedKey<1>;
using K2 = OrderedKey<2>;
using K3 = OrderedKey<3>;
using V1 = RecordValue<1>;
using V2 = RecordValue<2>;
using V3 = RecordValue<3>;
using InputPair = std::pair<K1*, V1*>;
using IntermediatePair = std::pair<K2*, V2*>;
using OutputPair = std::pair<K3*, V3*>;
using InputVec = std::vector<InputPair>;
using IntermediateVec = std::vector<IntermediatePair>;
using OutputVec = std::vector<OutputPair>;

struct MapReduceClient {
    virtual void map(const K1* key, const V1* value, void* context) const = 0;
    virtual void reduce(const IntermediateVec* group, void* context) const = 0;
};
