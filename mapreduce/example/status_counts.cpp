#include "MapReduceFramework.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {
struct Response : V1 {
    explicit Response(int code) : code(code) {}
    int code;
};

struct Bucket : K2, K3 {
    int number = 0;
    bool operator<(const K2& other) const override {
        return number < static_cast<const Bucket&>(other).number;
    }
    bool operator<(const K3& other) const override {
        return number < static_cast<const Bucket&>(other).number;
    }
};

struct Count : V3 {
    std::size_t value = 0;
};

class StatusCounts : public MapReduceClient {
public:
    StatusCounts(std::array<Bucket, 5>& buckets, std::array<Count, 5>& counts)
        : buckets(buckets), counts(counts) {}

    void map(const K1*, const V1* value, void* context) const override {
        const int category = static_cast<const Response*>(value)->code / 100;
        emit2(&buckets[category - 1], nullptr, context);
    }

    void reduce(const IntermediateVec* group, void* context) const override {
        auto* bucket = static_cast<Bucket*>(group->front().first);
        auto& count = counts[bucket->number - 1];
        count.value = group->size();
        emit3(bucket, &count, context);
    }

private:
    std::array<Bucket, 5>& buckets;
    std::array<Count, 5>& counts;
};
} // namespace

int main(int argc, char** argv)
{
    int workers = 4;
    if (argc > 1) {
        std::istringstream arg(argv[1]);
        if (!(arg >> workers) || workers < 1 || !arg.eof() || argc > 3) {
            std::cerr << "usage: mapreduce_demo [positive-worker-count [status-file]]\n";
            return 1;
        }
    }

    std::istringstream sample("200 201 404 200 503 304 403 204 502 200");
    std::ifstream file;
    if (argc == 3) {
        file.open(argv[2]);
        if (!file) {
            std::cerr << "cannot open status file\n";
            return 1;
        }
    }
    std::istream& stream = argc == 3 ? static_cast<std::istream&>(file) : sample;
    std::vector<Response> responses;
    std::string token;
    while (stream >> token) {
        if (token.size() != 3 || token[0] < '1' || token[0] > '5' ||
            token.find_first_not_of("0123456789") != std::string::npos) {
            std::cerr << "expected a three-digit HTTP response status from 100 to 599\n";
            return 1;
        }
        responses.emplace_back(std::stoi(token));
    }
    if (stream.bad()) {
        std::cerr << "failed to read status file\n";
        return 1;
    }

    InputVec input;
    for (auto& response : responses) {
        input.emplace_back(nullptr, &response);
    }
    std::array<Bucket, 5> buckets;
    std::array<Count, 5> counts;
    for (std::size_t i = 0; i < buckets.size(); ++i) {
        buckets[i].number = static_cast<int>(i) + 1;
    }

    StatusCounts client(buckets, counts);
    OutputVec output;
    auto job = startMapReduceJob(client, input, output, workers);
    closeJobHandle(job);
    std::sort(output.begin(), output.end(), [](const OutputPair& a, const OutputPair& b) {
        return *a.first < *b.first;
    });
    for (const auto& entry : output) {
        std::cout << static_cast<const Bucket*>(entry.first)->number << "xx "
                  << static_cast<const Count*>(entry.second)->value << '\n';
    }
}
