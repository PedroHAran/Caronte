#pragma once

#include <string>

namespace caronte {

// Genera un UUID v4 estandar (36 caracteres) para claves primarias sincronizables (RNF-04).
[[nodiscard]] std::string generate_uuid_v4();

} // namespace caronte
