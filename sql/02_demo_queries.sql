SELECT
    name,
    origin
FROM system.functions
WHERE name IN
(
    'calculate_dickey_fuller_stat_test',
    'calculate_autocorrelation_function',
    'calculate_partial_autocorrelation_function',
    'estimate_sarimax_forecast',
    'calculate_diebold_mariano_stat_test'
)
ORDER BY name;

WITH
    (SELECT groupArray(demand) FROM (SELECT demand FROM econ_udf.monthly_metrics ORDER BY month)) AS series
SELECT calculate_dickey_fuller_stat_test(series, 1) AS dickey_fuller_stat;

WITH
    (SELECT groupArray(demand) FROM (SELECT demand FROM econ_udf.monthly_metrics ORDER BY month)) AS series
SELECT calculate_autocorrelation_function(series, 12) AS acf_values;

WITH
    (SELECT groupArray(demand) FROM (SELECT demand FROM econ_udf.monthly_metrics ORDER BY month)) AS series
SELECT calculate_partial_autocorrelation_function(series, 12) AS pacf_values;

WITH
    (SELECT groupArray(demand) FROM (SELECT demand FROM econ_udf.monthly_metrics ORDER BY month)) AS series,
    (SELECT groupArray(marketing) FROM (SELECT marketing FROM econ_udf.monthly_metrics ORDER BY month)) AS exog,
    [63.0, 65.0, 70.0, 74.0, 79.0, 84.0] AS future_exog
SELECT estimate_sarimax_forecast(
    series,
    exog,
    future_exog,
    2,
    1,
    1,
    1,
    1,
    1,
    12,
    6
) AS sarimax_forecast;

WITH
    (SELECT groupArray(actual) FROM (SELECT actual FROM econ_udf.forecast_comparison ORDER BY month)) AS actual,
    (SELECT groupArray(forecast_model_a) FROM (SELECT forecast_model_a FROM econ_udf.forecast_comparison ORDER BY month)) AS forecast_a,
    (SELECT groupArray(forecast_model_b) FROM (SELECT forecast_model_b FROM econ_udf.forecast_comparison ORDER BY month)) AS forecast_b
SELECT calculate_diebold_mariano_stat_test(actual, forecast_a, forecast_b, 1) AS diebold_mariano_stat;
