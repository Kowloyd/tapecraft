// MagneticHysteresis — Jiles-Atherton ferromagnetic hysteresis model, solved with 2nd-order
// Runge-Kutta per sample (intended to run oversampled). Original implementation of the published
// J-A differential equation; parameters are mapped from user controls in ClassicEngine.
//
//   dM/dt = [ (1-c) dM_irr + c * Ms/a * L'(Q) * dH/dt ] / (1 - c*alpha*Ms/a*L'(Q))
//   Q = (H + alpha*M)/a,  L(x) = coth(x) - 1/x  (Langevin)
#pragma once
#include <cmath>

namespace tc::classic
{

class MagneticHysteresis
{
public:
    void setSampleRate (double fs) noexcept { T = 1.0 / fs; }

    void setParams (double Ms_, double a_, double alpha_, double k_, double c_) noexcept
    {
        Ms = Ms_; a = a_; alpha = alpha_; k = k_; c = c_;
        // small-signal gain (reversible part) used for makeup normalisation
        const double g = c * Ms / (3.0 * a);
        const double denom = 1.0 - c * alpha * Ms / (3.0 * a);
        smallSignalGain = denom > 1.0e-3 ? g / denom : g;
        makeup = smallSignalGain > 1.0e-4 ? 1.0 / smallSignalGain : 1.0;
        if (makeup > 60.0) makeup = 60.0;
    }

    void reset() noexcept { M = 0.0; Hprev = 0.0; Hdprev = 0.0; }

    double process (double H) noexcept
    {
        const double Hd = (H - Hprev) / T;
        const double Hmid = 0.5 * (H + Hprev);
        const double Hdmid = 0.5 * (Hd + Hdprev);

        const double k1 = T * dMdt (M, Hprev, Hdprev);
        const double k2 = T * dMdt (M + 0.5 * k1, Hmid, Hdmid);
        double Mn = M + k2;

        if (! std::isfinite (Mn)) Mn = 0.0;
        const double lim = Ms * 1.2;
        if (Mn > lim) Mn = lim; else if (Mn < -lim) Mn = -lim;

        M = Mn;
        Hprev = H;
        Hdprev = Hd;
        return M * makeup;
    }

    double getMakeup() const noexcept { return makeup; }

private:
    static double langevin (double x) noexcept
    {
        if (std::abs (x) < 1.0e-4) return x / 3.0;
        return 1.0 / std::tanh (x) - 1.0 / x;
    }
    static double langevinD (double x) noexcept
    {
        if (std::abs (x) < 1.0e-4) return 1.0 / 3.0;
        const double ct = 1.0 / std::tanh (x);
        return 1.0 / (x * x) - ct * ct + 1.0;
    }

    double dMdt (double m, double h, double hd) const noexcept
    {
        const double Q = (h + alpha * m) / a;
        const double L = langevin (Q);
        const double Lp = langevinD (Q);
        const double Mdiff = Ms * L - m;
        const double delta = hd >= 0.0 ? 1.0 : -1.0;
        const double deltaM = ((delta > 0.0) == (Mdiff > 0.0)) ? 1.0 : 0.0;

        double den1 = (1.0 - c) * delta * k - alpha * Mdiff;
        if (std::abs (den1) < 1.0e-6) den1 = den1 < 0.0 ? -1.0e-6 : 1.0e-6;

        const double t1 = (1.0 - c) * deltaM * Mdiff / den1 * hd;
        const double t2 = c * Ms / a * hd * Lp;
        double den2 = 1.0 - c * alpha * Ms / a * Lp;
        if (std::abs (den2) < 1.0e-6) den2 = 1.0e-6;
        return (t1 + t2) / den2;
    }

    double T = 1.0 / 96000.0;
    double Ms = 1.0, a = 0.3, alpha = 1.6e-3, k = 0.47, c = 0.5;
    double M = 0.0, Hprev = 0.0, Hdprev = 0.0;
    double smallSignalGain = 1.0, makeup = 1.0;
};

} // namespace tc::classic
