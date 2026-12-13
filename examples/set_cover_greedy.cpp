// Example: greedy set cover.
//
// A team needs people who together know every skill a project requires. Each candidate
// knows some of the skills and asks for a salary. Who should be hired so that every skill
// is covered at the lowest total cost?
//
// Each skill is an element, each candidate is a set (the skills they know), and the
// salary is the set's weight.

#include <approximo/set_cover/greedy.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace approximo::set_cover;

int main() {
    const std::vector<std::string> skills = {
        "C++", "Python", "SQL", "Linux", "Networking", "Machine learning", "Frontend", "Testing"};

    struct Candidate { std::string name; std::vector<Element> skills; double salary; };
    const std::vector<Candidate> candidates = {
        {"Alice", {0, 3, 4},       90.0},   // C++, Linux, Networking
        {"Bob",   {1, 2, 5},       85.0},   // Python, SQL, Machine learning
        {"Carol", {0, 1, 2, 3, 7}, 150.0},  // C++, Python, SQL, Linux, Testing
        {"Dave",  {6, 7},          60.0},   // Frontend, Testing
        {"Eve",   {4, 5, 6},       95.0},   // Networking, Machine learning, Frontend
        {"Frank", {2, 7},          40.0},   // SQL, Testing
    };

    std::vector<std::vector<Element>> sets;
    std::vector<double> weights;
    for (const auto& c : candidates) {
        sets.push_back(c.skills);
        weights.push_back(c.salary);
    }

    SetCover problem(skills.size(), sets, weights);

    // Greedy is SetCover's default algorithm, so this is the same as problem.solve(Greedy{}).
    // Greedy is not optimal here: it starts with cheap Frank, who ends up redundant once
    // Bob and Dave are hired. Alice + Bob + Dave (235) is the cheapest team. The
    // certified ratio below shows how close greedy is proven to be without knowing that.
    auto result = problem.solve();

    std::printf("Hire:\n");
    for (std::size_t i : result.solution) {
        std::string known;
        for (Element s : problem.set(i)) known += (known.empty() ? "" : ", ") + skills[s];
        std::printf("  %-6s (salary %5.1f) knows: %s\n",
                    candidates[i].name.c_str(), candidates[i].salary, known.c_str());
    }

    std::printf("\nAlgorithm:     %s\n", std::string(result.algorithm).c_str());
    std::printf("Total salary:  %.1f\n", result.value);
    std::printf("Guarantee:     %s\n", result.guarantee.describe().c_str());
    std::printf("Lower bound:   %.1f  (no team can cost less)\n", *result.bound);
    if (auto r = result.certified_ratio())
        std::printf("Certified:     within %.3fx of the cheapest team on this instance\n", *r);
    std::printf("Runtime:       %lld ns\n", static_cast<long long>(result.runtime.count()));
}
