-- sde.lua: Stochastic Differential Equation Euler solver (1 NFE)
-- Predicts x0 then re-noises with Philox random numbers.
-- The step itself runs in C++ (src/solvers/solver-sde.h): hot-step-sampler.h calls it
-- instead of step() below, because Lua has no Philox helper. This file supplies the
-- metadata; step() is the plain Euler fallback for callers without that dispatch.

solver = {
    name        = "sde",
    display     = "SDE (Stochastic)",
    description = "SDE Euler with Philox re-noising for diversity",
    nfe         = 1,
    order       = 1,
    needs_model = false,
    stateful    = false,
    stochastic  = true,
}

function step(xt, vt, t_curr, t_prev, n)
    local dt = t_curr - t_prev
    for i = 0, n - 1 do
        xt[i] = xt[i] - vt[i] * dt
    end
end
