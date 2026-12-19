#include "math/catalog.hpp"

#include "math/dist.hpp"
#include "math/functions.hpp"

namespace math {

namespace {

// Display order: trig, logs, combinatorics, misc. Summaries must fit
// the help screen's ~26-char column. Constexpr keeps the table in .rodata
// (Flash) instead of .data (SRAM) on RP2040/RP2350.
constexpr FnDescriptor kCatalog[] = {
    {"sin", "sin(x)", "Sine (angle mode)", fn::sin_am, 1},
    {"cos", "cos(x)", "Cosine (angle mode)", fn::cos_am, 1},
    {"tan", "tan(x)", "Tangent (angle mode)", fn::tan_am, 1},
    {"asin", "asin(x)", "Inverse sine", fn::asin_am, 1},
    {"acos", "acos(x)", "Inverse cosine", fn::acos_am, 1},
    {"atan", "atan(x)", "Inverse tangent", fn::atan_am, 1},
    {"log", "log(x)", "Log base 10", fn::log10_ti, 1},
    {"ln", "ln(x)", "Natural log", fn::ln_nat, 1},
    {"fac", "fac(n)", "Factorial (also n!)", fn::factorial, 1},
    {"ncr", "ncr(n, r)", "n choose r", fn::ncr, 2},
    {"npr", "npr(n, r)", "Permutations", fn::npr, 2},
    {"rand", "rand()", "Random in [0, 1)", fn::rand01, 0},
    {"round", "round(x, n)", "Round to n decimals", fn::round_n, 2},
    {"min", "min(a, b)", "Smaller of a and b", fn::min2, 2},
    {"max", "max(a, b)", "Larger of a and b", fn::max2, 2},
    {"deg", "deg(x)", "Radians to degrees", fn::deg, 1},
    {"rad", "rad(x)", "Degrees to radians", fn::rad, 1},
    // List functions (Phase 3A): help-only rows (fn == nullptr) — they
    // take list arguments, which tinyexpr can't, so math::listexpr
    // intercepts them before the engine sees the expression.
    {"sum", "sum(l)", "Sum of list elements", nullptr, 1},
    {"prod", "prod(l)", "Product of elements", nullptr, 1},
    {"length", "length(l)", "List element count", nullptr, 1},
    {"sort_asc", "sort_asc(l)", "Sort list ascending", nullptr, 1},
    {"sort_desc", "sort_desc(l)", "Sort list descending", nullptr, 1},
    {"cumsum", "cumsum(l)", "Cumulative sums", nullptr, 1},
    {"delta_list", "delta_list(l)", "Pairwise differences", nullptr, 1},
    {"seq", "seq(f,v,lo,hi,st)", "Sequence into a list", nullptr, 5},
    // D24 additions: list generator + scalar reductions.
    {"range", "range(lo,hi,st?)", "List lo..hi, step 1", nullptr, 3},
    {"mean", "mean(l)", "Mean of elements", nullptr, 1},
    {"median", "median(l)", "Median of elements", nullptr, 1},
    {"stdev", "stdev(l)", "Sample stddev (Sx)", nullptr, 1},
    // Distributions (Phase 3C, D25). Full arity — tinyexpr has no
    // default args (spec §5.3). Continuous cdf = P(lo<=X<=hi),
    // inv = lower-tail inverse; long signatures push the help summary
    // column right, so keep these summaries short.
    {"normal_pdf", "normal_pdf(x,mu,sd)", "Normal density", dist::normal_pdf, 3},
    {"normal_cdf", "normal_cdf(lo,hi,mu,sd)", "P(lo<=X<=hi)", dist::normal_cdf, 4},
    {"normal_inv", "normal_inv(area,mu,sd)", "Inverse CDF", dist::normal_inv, 3},
    {"t_pdf", "t_pdf(x,df)", "Student t density", dist::t_pdf, 2},
    {"t_cdf", "t_cdf(lo,hi,df)", "t P(lo<=X<=hi)", dist::t_cdf, 3},
    {"t_inv", "t_inv(area,df)", "t inverse CDF", dist::t_inv, 2},
    {"chisq_pdf", "chisq_pdf(x,df)", "Chi-sq density", dist::chisq_pdf, 2},
    {"chisq_cdf", "chisq_cdf(lo,hi,df)", "P(lo<=X<=hi)", dist::chisq_cdf, 3},
    {"chisq_inv", "chisq_inv(area,df)", "Chi-sq inv CDF", dist::chisq_inv, 2},
    {"f_pdf", "f_pdf(x,d1,d2)", "F density", dist::f_pdf, 3},
    {"f_cdf", "f_cdf(lo,hi,d1,d2)", "F P(lo<=X<=hi)", dist::f_cdf, 4},
    {"f_inv", "f_inv(area,d1,d2)", "F inverse CDF", dist::f_inv, 3},
    {"binomial_pmf", "binomial_pmf(k,n,p)", "P(X=k)", dist::binomial_pmf, 3},
    {"binomial_cdf", "binomial_cdf(k,n,p)", "P(X<=k)", dist::binomial_cdf, 3},
    {"poisson_pmf", "poisson_pmf(k,lam)", "P(X=k)", dist::poisson_pmf, 2},
    {"poisson_cdf", "poisson_cdf(k,lam)", "P(X<=k)", dist::poisson_cdf, 2},
    {"geometric_pmf", "geometric_pmf(k,p)", "P(1st success=k)", dist::geometric_pmf, 2},
    {"geometric_cdf", "geometric_cdf(k,p)", "P(X<=k)", dist::geometric_cdf, 2},
    // Matrices (Phase 4A): help-only rows — [A]-[J] arguments are
    // intercepted by math::matexpr before the engine. Also [A]^-1,
    // [A]^T, [A](r,c), and `-> [C]` store (see help text).
    {"det", "det([A])", "Determinant", nullptr, 1},
    {"inverse", "inverse([A])", "Matrix inverse", nullptr, 1},
    {"transpose", "transpose([A])", "Transpose", nullptr, 1},
    {"rref", "rref([A])", "Reduced row echelon", nullptr, 1},
    {"ref", "ref([A])", "Row echelon form", nullptr, 1},
    {"rank", "rank([A])", "Matrix rank", nullptr, 1},
    {"identity", "identity(n)", "n x n identity", nullptr, 1},
    {"augment", "augment([A],[B])", "Concat columns", nullptr, 2},
    {"dim", "dim([A])", "{rows, cols} list", nullptr, 1},
    {"eigenvals", "eigenvals([A])", "Real eigenvalues", nullptr, 1},
    {"eig", "eig([A])", "Eigenvalues (alias)", nullptr, 1},
    {"eigenvec", "eigenvec([A])", "Eigenvector columns", nullptr, 1},
    // Numeric solver (Phase 4A): solve_expr intercepts; bare `solve`
    // opens the solver screen.
    {"solve", "solve(f,x,lo,hi)", "Root of f (or guess)", nullptr, 4},
    // 4D data/catalog glue (Batch 5): all intercepted before the
    // engine (list/matrix/string arguments).
    {"dot", "dot(A,B)", "Dot product (lists)", nullptr, 2},
    {"cross", "cross(A,B)", "Cross product (3-elem)", nullptr, 2},
    {"norm", "norm(A)", "Euclid/Frobenius norm", nullptr, 1},
    {"convert", "convert(v, mi, km)", "Unit conversion", nullptr, 3},
    {"list2mat", "list2mat(l1,l2)", "Lists to columns", nullptr, 2},
    {"mat2list", "mat2list([A],l1)", "Columns to lists", nullptr, 2},
};

constexpr int kCount = sizeof(kCatalog) / sizeof(kCatalog[0]);
static_assert(kCount <= kMaxCatalogEntries, "grow kMaxCatalogEntries");

// Scientific constants (4D.17): CODATA 2018/2022 values, TI-84-style
// set. Summaries fit the picker's ~26-char column.
const ConstDescriptor kConstants[] = {
    {"clight", "c", "Speed of light (m/s)", 299792458.0},
    {"grav", "g", "Std gravity (m/s2)", 9.80665},
    {"bigg", "G", "Gravitational const", 6.67430e-11},
    {"planck", "h", "Planck (J s)", 6.62607015e-34},
    {"hbar", "hbar", "Reduced Planck (J s)", 1.054571817e-34},
    {"navo", "Na", "Avogadro (1/mol)", 6.02214076e23},
    {"boltz", "kB", "Boltzmann (J/K)", 1.380649e-23},
    {"rgas", "R", "Gas const (J/mol K)", 8.314462618},
    {"faraday", "F", "Faraday (C/mol)", 96485.33212},
    {"qe", "e-", "Elementary charge (C)", 1.602176634e-19},
    {"melec", "me", "Electron mass (kg)", 9.1093837139e-31},
    {"mprot", "mp", "Proton mass (kg)", 1.67262192595e-27},
    {"mneut", "mn", "Neutron mass (kg)", 1.67492750056e-27},
    {"amu", "u", "Atomic mass unit (kg)", 1.66053906892e-27},
    {"eps0", "eps0", "Vacuum permittivity", 8.8541878188e-12},
    {"mu0", "mu0", "Vacuum permeability", 1.25663706127e-6},
};

constexpr int kConstCount = sizeof(kConstants) / sizeof(kConstants[0]);
static_assert(kConstCount <= kMaxConstants, "grow kMaxConstants");

}  // namespace

void* FnDescriptor::te_address() const {
    if (!has_fn) {
        return nullptr;
    }
    switch (arity) {
        case 0:
            return reinterpret_cast<void*>(fn.f0);
        case 1:
            return reinterpret_cast<void*>(fn.f1);
        case 2:
            return reinterpret_cast<void*>(fn.f2);
        case 3:
            return reinterpret_cast<void*>(fn.f3);
        case 4:
            return reinterpret_cast<void*>(fn.f4);
        default:
            return nullptr;
    }
}

const ConstDescriptor* constants(int* count) {
    *count = kConstCount;
    return kConstants;
}

const FnDescriptor* catalog(int* count) {
    *count = kCount;
    return kCatalog;
}

}  // namespace math
