# EcoClick UDF

Рабочий демонстрационный проект для темы "Эконометрические функции для базы данных ClickHouse".

Техническая идея: ClickHouse запускается в Docker, а эконометрические функции написаны на C++ и подключены как executable UDF.

## Состав

- `src/main.cpp` - C++ модуль с эконометрическими алгоритмами.
- `CMakeLists.txt` - сборка C++ модуля.
- `docker-compose.yml` - запуск ClickHouse.
- `docker/Dockerfile` - сборка образа с ClickHouse и C++ UDF.
- `docker/clickhouse/functions/econ_function.xml` - конфигурация UDF.
- `sql/01_schema_and_data.sql` - тестовые таблицы и данные.
- `sql/02_demo_queries.sql` - демонстрационные SQL-запросы.

## Реализованные функции

- `calculate_dickey_fuller_stat_test(series, lag_count)` - статистика теста Дики-Фуллера.
- `calculate_autocorrelation_function(series, max_lag)` - ACF.
- `calculate_partial_autocorrelation_function(series, max_lag)` - PACF.
- `estimate_sarimax_forecast(series, exog, future_exog, p, d, q, P, D, Q, season, horizon)` - SARIMAX-прогноз с заданными параметрами.
- `calculate_diebold_mariano_stat_test(actual, forecast_a, forecast_b, horizon)` - статистика Diebold-Mariano.

## Запуск через WSL

Если Docker Desktop интегрирован с Ubuntu в WSL, из папки проекта:

```sh
wsl -d Ubuntu sh -lc 'docker compose build'
wsl -d Ubuntu sh -lc 'docker compose up -d'
```

Загрузить тестовые данные:

```sh
wsl -d Ubuntu sh -lc 'docker compose exec -T clickhouse clickhouse-client --multiquery < sql/01_schema_and_data.sql'
```

Запустить демонстрационные запросы:

```sh
wsl -d Ubuntu sh -lc 'docker compose exec -T clickhouse clickhouse-client --multiquery < sql/02_demo_queries.sql'
```

Остановить стенд:

```sh
wsl -d Ubuntu sh -lc 'docker compose down'
```

## Запуск из PowerShell

Если Docker Desktop не подключен к Ubuntu в WSL, команды можно выполнить из PowerShell:

```powershell
docker compose build
docker compose up -d
Get-Content -Raw .\sql\01_schema_and_data.sql | docker compose exec -T clickhouse clickhouse-client --multiquery
Get-Content -Raw .\sql\02_demo_queries.sql | docker compose exec -T clickhouse clickhouse-client --multiquery
```

Остановить стенд:

```powershell
docker compose down
```

## Проверка загрузки UDF

```sql
SELECT
    name,
    origin
FROM system.functions
WHERE origin = 'ExecutableUserDefined'
ORDER BY name;
```

В результате должны отображаться пять функций проекта с origin `ExecutableUserDefined`.

## Примечание по SARIMAX

В проекте реализован SARIMAX-прогноз с заданными параметрами модели. Автоматический подбор параметров AutoSARIMAX в техническую часть не входит.
