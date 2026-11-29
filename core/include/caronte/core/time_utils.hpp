#pragma once

#include <string>
#include <string_view>

namespace caronte {

// Devuelve la fecha y hora actual en formato UTC ISO-8601 (ej. "2026-11-29T21:20:00Z").
[[nodiscard]] std::string utc_now_iso8601();

// Valida fechas con formato estricto YYYY-MM-DD (incluye comprobacion real de calendario).
[[nodiscard]] bool is_valid_iso_date(std::string_view date);

// Valida meses con formato estricto YYYY-MM.
[[nodiscard]] bool is_valid_iso_month(std::string_view month);

} // namespace caronte
