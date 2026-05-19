#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using Matrix = std::vector<std::vector<double>>;

constexpr double kEps = 1e-10;

double nan_value() {
    return std::numeric_limits<double>::quiet_NaN();
}

std::vector<std::string> split_tab(const std::string& line) {
    std::vector<std::string> result;
    std::string current;
    for (char ch : line) {
        if (ch == '\t') {
            result.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    result.push_back(current);
    return result;
}

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

double parse_double(std::string value) {
    value = trim(value);
    if (value.empty() || value == "\\N") {
        return nan_value();
    }
    return std::stod(value);
}

std::size_t parse_size(std::string value) {
    value = trim(value);
    if (value.empty()) {
        return 0;
    }
    return static_cast<std::size_t>(std::stoull(value));
}

std::vector<double> parse_array(std::string value) {
    value = trim(value);
    if (value.empty() || value == "[]") {
        return {};
    }
    if (value.front() == '[') {
        value.erase(value.begin());
    }
    if (!value.empty() && value.back() == ']') {
        value.pop_back();
    }

    std::vector<double> result;
    std::string token;
    std::stringstream input(value);
    while (std::getline(input, token, ',')) {
        token = trim(token);
        if (!token.empty()) {
            result.push_back(parse_double(token));
        }
    }
    return result;
}

std::string format_double(double value) {
    if (std::isnan(value)) {
        return "nan";
    }
    if (std::isinf(value)) {
        return value > 0 ? "inf" : "-inf";
    }
    std::ostringstream out;
    out << std::setprecision(12) << value;
    return out.str();
}

std::string format_array(const std::vector<double>& values) {
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            out << ',';
        }
        out << format_double(values[i]);
    }
    out << ']';
    return out.str();
}

double mean(const std::vector<double>& values) {
    if (values.empty()) {
        return nan_value();
    }
    return std::accumulate(values.begin(), values.end(), 0.0) /
           static_cast<double>(values.size());
}

Matrix transpose_multiply(const Matrix& x) {
    if (x.empty()) {
        return {};
    }
    const std::size_t n = x.size();
    const std::size_t k = x.front().size();
    Matrix xtx(k, std::vector<double>(k, 0.0));
    for (std::size_t row = 0; row < n; ++row) {
        for (std::size_t i = 0; i < k; ++i) {
            for (std::size_t j = 0; j < k; ++j) {
                xtx[i][j] += x[row][i] * x[row][j];
            }
        }
    }
    return xtx;
}

std::vector<double> transpose_multiply(const Matrix& x, const std::vector<double>& y) {
    if (x.empty()) {
        return {};
    }
    const std::size_t n = x.size();
    const std::size_t k = x.front().size();
    std::vector<double> xty(k, 0.0);
    for (std::size_t row = 0; row < n; ++row) {
        for (std::size_t i = 0; i < k; ++i) {
            xty[i] += x[row][i] * y[row];
        }
    }
    return xty;
}

std::vector<double> solve_linear(Matrix a, std::vector<double> b) {
    const std::size_t n = a.size();
    if (n == 0 || b.size() != n) {
        return {};
    }

    for (std::size_t i = 0; i < n; ++i) {
        std::size_t pivot = i;
        for (std::size_t r = i + 1; r < n; ++r) {
            if (std::fabs(a[r][i]) > std::fabs(a[pivot][i])) {
                pivot = r;
            }
        }
        if (std::fabs(a[pivot][i]) < kEps) {
            a[i][i] += 1e-8;
            pivot = i;
        }
        if (pivot != i) {
            std::swap(a[pivot], a[i]);
            std::swap(b[pivot], b[i]);
        }

        const double diag = a[i][i];
        if (std::fabs(diag) < kEps) {
            continue;
        }
        for (std::size_t c = i; c < n; ++c) {
            a[i][c] /= diag;
        }
        b[i] /= diag;

        for (std::size_t r = 0; r < n; ++r) {
            if (r == i) {
                continue;
            }
            const double factor = a[r][i];
            for (std::size_t c = i; c < n; ++c) {
                a[r][c] -= factor * a[i][c];
            }
            b[r] -= factor * b[i];
        }
    }
    return b;
}

Matrix invert_matrix(Matrix a) {
    const std::size_t n = a.size();
    Matrix inv(n, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        inv[i][i] = 1.0;
    }

    for (std::size_t i = 0; i < n; ++i) {
        std::size_t pivot = i;
        for (std::size_t r = i + 1; r < n; ++r) {
            if (std::fabs(a[r][i]) > std::fabs(a[pivot][i])) {
                pivot = r;
            }
        }
        if (std::fabs(a[pivot][i]) < kEps) {
            a[i][i] += 1e-8;
            pivot = i;
        }
        if (pivot != i) {
            std::swap(a[pivot], a[i]);
            std::swap(inv[pivot], inv[i]);
        }

        const double diag = a[i][i];
        if (std::fabs(diag) < kEps) {
            continue;
        }
        for (std::size_t c = 0; c < n; ++c) {
            a[i][c] /= diag;
            inv[i][c] /= diag;
        }
        for (std::size_t r = 0; r < n; ++r) {
            if (r == i) {
                continue;
            }
            const double factor = a[r][i];
            for (std::size_t c = 0; c < n; ++c) {
                a[r][c] -= factor * a[i][c];
                inv[r][c] -= factor * inv[i][c];
            }
        }
    }
    return inv;
}

std::vector<double> ols(const Matrix& x, const std::vector<double>& y) {
    if (x.empty() || y.empty() || x.size() != y.size()) {
        return {};
    }
    Matrix xtx = transpose_multiply(x);
    for (std::size_t i = 0; i < xtx.size(); ++i) {
        xtx[i][i] += 1e-8;
    }
    return solve_linear(xtx, transpose_multiply(x, y));
}

double dot(const std::vector<double>& a, const std::vector<double>& b) {
    const std::size_t n = std::min(a.size(), b.size());
    double result = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        result += a[i] * b[i];
    }
    return result;
}

double autocovariance(const std::vector<double>& series, std::size_t lag, double avg) {
    if (series.empty() || lag >= series.size()) {
        return 0.0;
    }
    double result = 0.0;
    for (std::size_t i = lag; i < series.size(); ++i) {
        result += (series[i] - avg) * (series[i - lag] - avg);
    }
    return result / static_cast<double>(series.size());
}

std::vector<double> acf(const std::vector<double>& series, std::size_t max_lag) {
    std::vector<double> result(max_lag + 1, 0.0);
    if (series.size() < 2) {
        return result;
    }
    const double avg = mean(series);
    const double gamma0 = autocovariance(series, 0, avg);
    if (std::fabs(gamma0) < kEps) {
        result[0] = 1.0;
        return result;
    }
    for (std::size_t lag = 0; lag <= max_lag; ++lag) {
        result[lag] = autocovariance(series, lag, avg) / gamma0;
    }
    return result;
}

std::vector<double> pacf(const std::vector<double>& series, std::size_t max_lag) {
    std::vector<double> rho = acf(series, max_lag);
    std::vector<double> result(max_lag + 1, 0.0);
    if (max_lag == 0) {
        result[0] = 1.0;
        return result;
    }

    Matrix phi(max_lag + 1, std::vector<double>(max_lag + 1, 0.0));
    std::vector<double> variance(max_lag + 1, 0.0);
    result[0] = 1.0;
    variance[0] = 1.0;

    for (std::size_t k = 1; k <= max_lag; ++k) {
        double numerator = rho[k];
        for (std::size_t j = 1; j < k; ++j) {
            numerator -= phi[k - 1][j] * rho[k - j];
        }
        const double denominator = std::fabs(variance[k - 1]) < kEps ? kEps : variance[k - 1];
        phi[k][k] = numerator / denominator;
        for (std::size_t j = 1; j < k; ++j) {
            phi[k][j] = phi[k - 1][j] - phi[k][k] * phi[k - 1][k - j];
        }
        variance[k] = variance[k - 1] * (1.0 - phi[k][k] * phi[k][k]);
        result[k] = phi[k][k];
    }
    return result;
}

double adf_statistic(const std::vector<double>& series, std::size_t lag_count) {
    if (series.size() < lag_count + 5) {
        return nan_value();
    }

    std::vector<double> delta(series.size() - 1, 0.0);
    for (std::size_t i = 1; i < series.size(); ++i) {
        delta[i - 1] = series[i] - series[i - 1];
    }

    Matrix x;
    std::vector<double> y;
    for (std::size_t t = lag_count + 1; t < series.size(); ++t) {
        std::vector<double> row;
        row.push_back(1.0);
        row.push_back(series[t - 1]);
        for (std::size_t lag = 1; lag <= lag_count; ++lag) {
            row.push_back(delta[t - 1 - lag]);
        }
        x.push_back(row);
        y.push_back(delta[t - 1]);
    }

    const std::vector<double> beta = ols(x, y);
    if (beta.size() < 2 || x.size() <= beta.size()) {
        return nan_value();
    }

    double rss = 0.0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const double residual = y[i] - dot(x[i], beta);
        rss += residual * residual;
    }
    Matrix xtx = transpose_multiply(x);
    for (std::size_t i = 0; i < xtx.size(); ++i) {
        xtx[i][i] += 1e-8;
    }
    Matrix xtx_inv = invert_matrix(xtx);
    const double sigma2 = rss / static_cast<double>(x.size() - beta.size());
    const double se = std::sqrt(std::max(0.0, sigma2 * xtx_inv[1][1]));
    if (se < kEps) {
        return nan_value();
    }
    return beta[1] / se;
}

unsigned long long combination(std::size_t n, std::size_t k) {
    if (k > n) {
        return 0;
    }
    if (k > n - k) {
        k = n - k;
    }
    unsigned long long result = 1;
    for (std::size_t i = 1; i <= k; ++i) {
        result = result * (n - k + i) / i;
    }
    return result;
}

std::map<std::size_t, double> difference_coefficients(std::size_t d, std::size_t D, std::size_t season) {
    std::map<std::size_t, double> coeffs;
    season = std::max<std::size_t>(1, season);
    for (std::size_t i = 0; i <= d; ++i) {
        for (std::size_t j = 0; j <= D; ++j) {
            const std::size_t lag = i + j * season;
            const int sign = ((i + j) % 2 == 0) ? 1 : -1;
            coeffs[lag] += sign * static_cast<double>(combination(d, i) * combination(D, j));
        }
    }
    return coeffs;
}

std::size_t max_key(const std::map<std::size_t, double>& values) {
    std::size_t result = 0;
    for (const auto& item : values) {
        result = std::max(result, item.first);
    }
    return result;
}

std::vector<double> transform_series(
    const std::vector<double>& series,
    const std::map<std::size_t, double>& coeffs,
    std::size_t offset) {
    std::vector<double> result;
    for (std::size_t t = offset; t < series.size(); ++t) {
        double value = 0.0;
        for (const auto& [lag, coeff] : coeffs) {
            value += coeff * series[t - lag];
        }
        result.push_back(value);
    }
    return result;
}

std::vector<double> make_sarimax_features(
    const std::vector<double>& z,
    const std::vector<double>& residuals,
    std::size_t r,
    std::size_t original_t,
    const std::vector<double>& exog,
    double future_exog,
    bool use_future_exog,
    std::size_t p,
    std::size_t q,
    std::size_t P,
    std::size_t Q,
    std::size_t season,
    bool include_residuals) {
    std::vector<double> row;
    row.push_back(1.0);
    for (std::size_t lag = 1; lag <= p; ++lag) {
        row.push_back(r >= lag ? z[r - lag] : 0.0);
    }
    for (std::size_t lag = 1; lag <= P; ++lag) {
        const std::size_t seasonal_lag = lag * season;
        row.push_back(r >= seasonal_lag ? z[r - seasonal_lag] : 0.0);
    }
    if (!exog.empty() || use_future_exog) {
        if (use_future_exog) {
            row.push_back(future_exog);
        } else {
            const std::size_t idx = std::min(original_t, exog.empty() ? 0 : exog.size() - 1);
            row.push_back(exog.empty() ? 0.0 : exog[idx]);
        }
    }
    if (include_residuals) {
        for (std::size_t lag = 1; lag <= q; ++lag) {
            row.push_back(r >= lag ? residuals[r - lag] : 0.0);
        }
        for (std::size_t lag = 1; lag <= Q; ++lag) {
            const std::size_t seasonal_lag = lag * season;
            row.push_back(r >= seasonal_lag ? residuals[r - seasonal_lag] : 0.0);
        }
    }
    return row;
}

std::vector<double> estimate_sarimax_forecast(
    const std::vector<double>& series,
    const std::vector<double>& exog,
    const std::vector<double>& future_exog,
    std::size_t p,
    std::size_t d,
    std::size_t q,
    std::size_t P,
    std::size_t D,
    std::size_t Q,
    std::size_t season,
    std::size_t horizon) {
    if (series.size() < 8 || horizon == 0) {
        return {};
    }
    season = std::max<std::size_t>(1, season);

    const auto coeffs = difference_coefficients(d, D, season);
    const std::size_t offset = max_key(coeffs);
    if (series.size() <= offset + 3) {
        return {};
    }

    std::vector<double> z = transform_series(series, coeffs, offset);
    const std::size_t max_ar_lag = std::max(p, P * season);
    const std::size_t max_ma_lag = std::max(q, Q * season);
    const std::size_t model_lag = std::max<std::size_t>(1, std::max(max_ar_lag, max_ma_lag));
    if (z.size() <= model_lag + 2) {
        return {};
    }

    Matrix x_initial;
    std::vector<double> y_initial;
    for (std::size_t r = model_lag; r < z.size(); ++r) {
        x_initial.push_back(make_sarimax_features(
            z, {}, r, offset + r, exog, 0.0, false, p, 0, P, 0, season, false));
        y_initial.push_back(z[r]);
    }
    std::vector<double> beta_initial = ols(x_initial, y_initial);

    std::vector<double> residuals(z.size(), 0.0);
    for (std::size_t r = model_lag; r < z.size(); ++r) {
        const auto row = make_sarimax_features(
            z, residuals, r, offset + r, exog, 0.0, false, p, 0, P, 0, season, false);
        residuals[r] = z[r] - dot(row, beta_initial);
    }

    Matrix x_final;
    std::vector<double> y_final;
    for (std::size_t r = model_lag; r < z.size(); ++r) {
        x_final.push_back(make_sarimax_features(
            z, residuals, r, offset + r, exog, 0.0, false, p, q, P, Q, season, true));
        y_final.push_back(z[r]);
    }
    std::vector<double> beta = ols(x_final, y_final);

    std::vector<double> z_history = z;
    std::vector<double> residual_history = residuals;
    std::vector<double> y_history = series;
    std::vector<double> forecast;
    forecast.reserve(horizon);

    for (std::size_t h = 0; h < horizon; ++h) {
        const std::size_t r = z_history.size();
        const std::size_t original_t = y_history.size();
        const double future_x = future_exog.empty()
            ? (exog.empty() ? 0.0 : exog.back())
            : future_exog[std::min(h, future_exog.size() - 1)];

        const auto row = make_sarimax_features(
            z_history,
            residual_history,
            r,
            original_t,
            exog,
            future_x,
            true,
            p,
            q,
            P,
            Q,
            season,
            true);
        double z_pred = dot(row, beta);

        double y_pred = z_pred;
        for (const auto& [lag, coeff] : coeffs) {
            if (lag == 0 || std::fabs(coeff) < kEps) {
                continue;
            }
            const std::size_t source = y_history.size() - lag;
            y_pred -= coeff * y_history[source];
        }

        z_history.push_back(z_pred);
        residual_history.push_back(0.0);
        y_history.push_back(y_pred);
        forecast.push_back(y_pred);
    }

    return forecast;
}

double diebold_mariano_statistic(
    const std::vector<double>& actual,
    const std::vector<double>& forecast_a,
    const std::vector<double>& forecast_b,
    std::size_t horizon) {
    const std::size_t n = std::min(actual.size(), std::min(forecast_a.size(), forecast_b.size()));
    if (n < 3) {
        return nan_value();
    }

    std::vector<double> d(n, 0.0);
    for (std::size_t i = 0; i < n; ++i) {
        const double e1 = actual[i] - forecast_a[i];
        const double e2 = actual[i] - forecast_b[i];
        d[i] = e1 * e1 - e2 * e2;
    }

    const double avg = mean(d);
    double variance = 0.0;
    for (double value : d) {
        variance += (value - avg) * (value - avg);
    }
    variance /= static_cast<double>(n);

    const std::size_t max_lag = horizon > 0 ? std::min(horizon - 1, n - 1) : 0;
    for (std::size_t lag = 1; lag <= max_lag; ++lag) {
        double gamma = 0.0;
        for (std::size_t t = lag; t < n; ++t) {
            gamma += (d[t] - avg) * (d[t - lag] - avg);
        }
        gamma /= static_cast<double>(n);
        const double weight = 1.0 - static_cast<double>(lag) / static_cast<double>(max_lag + 1);
        variance += 2.0 * weight * gamma;
    }

    if (variance <= kEps) {
        return nan_value();
    }
    return avg / std::sqrt(variance / static_cast<double>(n));
}

std::string dispatch(const std::string& operation, const std::vector<std::string>& fields) {
    if (operation == "adf") {
        if (fields.size() < 2) {
            return "nan";
        }
        return format_double(adf_statistic(parse_array(fields[0]), parse_size(fields[1])));
    }
    if (operation == "acf") {
        if (fields.size() < 2) {
            return "[]";
        }
        return format_array(acf(parse_array(fields[0]), parse_size(fields[1])));
    }
    if (operation == "pacf") {
        if (fields.size() < 2) {
            return "[]";
        }
        return format_array(pacf(parse_array(fields[0]), parse_size(fields[1])));
    }
    if (operation == "sarimax") {
        if (fields.size() < 11) {
            return "[]";
        }
        return format_array(estimate_sarimax_forecast(
            parse_array(fields[0]),
            parse_array(fields[1]),
            parse_array(fields[2]),
            parse_size(fields[3]),
            parse_size(fields[4]),
            parse_size(fields[5]),
            parse_size(fields[6]),
            parse_size(fields[7]),
            parse_size(fields[8]),
            parse_size(fields[9]),
            parse_size(fields[10])));
    }
    if (operation == "dm") {
        if (fields.size() < 4) {
            return "nan";
        }
        return format_double(diebold_mariano_statistic(
            parse_array(fields[0]),
            parse_array(fields[1]),
            parse_array(fields[2]),
            parse_size(fields[3])));
    }
    return "nan";
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: econ_udf <adf|acf|pacf|sarimax|dm>\n";
        return 1;
    }

    const std::string operation = argv[1];
    std::string line;
    while (std::getline(std::cin, line)) {
        try {
            std::cout << dispatch(operation, split_tab(line)) << '\n';
        } catch (const std::exception&) {
            if (operation == "acf" || operation == "pacf" || operation == "sarimax") {
                std::cout << "[]\n";
            } else {
                std::cout << "nan\n";
            }
        }
        std::cout.flush();
    }
    return 0;
}
