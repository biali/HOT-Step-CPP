// test-solver-sde.cpp: the SDE step re-noises the predicted x0 (it is not an Euler step),
// repeats exactly for the same seed, and changes with the seed and the step.
#include "solvers/solver-sde.h"

#include <cmath>
#include <cstdio>
#include <vector>

static const int   N  = 4096;
static const float T0 = 0.9f, T1 = 0.75f;

static std::vector<float> run(int64_t seed, int step) {
    std::vector<float> xt(N, 0.5f), vt(N, 0.2f);
    SolverState        state;
    state.seeds      = &seed;
    state.batch_n    = 1;
    state.n_per      = N;
    state.step_index = step;
    solver_sde_step(xt.data(), vt.data(), T0, T1, N, state, nullptr, nullptr);
    return xt;
}

static int check(bool ok, const char * what) {
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    return ok ? 0 : 1;
}

int main() {
    const std::vector<float> a = run(7, 0);
    double mean = 0, var = 0;
    for (float v : a) mean += v / N;
    for (float v : a) var += (v - mean) * (v - mean) / N;
    const double x0 = 0.5 - 0.2 * T0;

    int fails = 0;
    fails += check(std::fabs(mean - (1 - T1) * x0) < 0.05, "mean is the scaled x0 prediction");
    fails += check(std::fabs(std::sqrt(var) - T1) < 0.05, "spread is the next step's noise level");
    fails += check(a == run(7, 0), "same seed and step repeat exactly");
    fails += check(a != run(8, 0), "another seed differs");
    fails += check(a != run(7, 1), "another step differs");
    return fails;
}
