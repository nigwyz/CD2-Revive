#pragma once

namespace troy::config {

class Store;

// Fills the store with the built-in defaults (generated from settings.example.json).
void RegisterDefaults(Store& store);

}  // namespace troy::config
