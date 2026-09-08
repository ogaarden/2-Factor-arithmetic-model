# 2-Factor-arithmetic-model
Model electricity prices


Run the cpp file locally, and you will get a local file strompris_csv, then run the python file and see your visualisation of prices. 

Electricity prices exhibit unique characteristics compared to traditional financial assets: mean-reversion, strong seasonal patterns, spikes (jump diffusion or extreme volatility), and multi-factor dynamics where short-term shocks behave differently from long-term trends. 

This repository implements a **Two-Factor Arithmetic Model** in C++ to capture these dynamics efficiently via Monte Carlo simulation, outputting granular path data that can be analyzed and visualized using the accompanying Python scripts.

---

## Math

The spot price $S_t$ is modeled as the sum of two distinct factors plus deterministic seasonal components:

$$S_t = f(t) + X_t + Y_t$$

Where:
- $f(t)$: Deterministic seasonal/trend component capturing daily and seasonal periodicity.
- $X_t$: Short-term factor capturing immediate shocks, spikes, and fast mean-reversion.
- $Y_t$: Long-term factor capturing baseline equilibrium shifts and slower mean-reversion.

The stochastic factors are driven by Ornstein-Uhlenbeck processes defined by stochastic differential equations (SDEs):
- $dX_t = -\alpha_X X_t dt + \sigma_X dW_t^{(1)}$
- $dY_t = -\alpha_Y Y_t dt + \sigma_Y dW_t^{(2)}$
