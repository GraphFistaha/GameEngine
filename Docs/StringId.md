# Interned string identifiers

Use [StringId](../Source/GameFramework/Utility/StringId.hpp) for repeated names such as asset categories and material parameters. A UUID identifies one resource. A string identifier compares the exact text of a name, including case.

```cpp
#include <Utility/StringId.hpp>
#include <unordered_map>

using GameFramework::StringId;

std::unordered_map<StringId, float> parameters;
parameters.emplace(StringId{"Roughness"}, 0.5f);
const float roughness = parameters.at(StringId{"Roughness"});
```

The default value and an empty string both produce a false identifier. Each distinct nonempty name gets a four-byte identity. Copies, equality and hashing operate on that identity. Use `GetString()` to retrieve a borrowed view and persist the original text. Hashes and numeric identities can vary across launches.

## Ownership and threading

The [pool](../Source/GameFramework/Utility/StringId.cpp) lives in the shared GameFramework library. It copies new text, so callers may release the input immediately. Plugins linked to that library share the same pool. Views survive growth of the table and unloading the plugin that supplied the name. Release them before unloading GameFramework.

Concurrent construction and lookup synchronize access to the pool. The pool retains every distinct name for its lifetime. Use ordinary strings for arbitrary input, file contents and other unbounded data. The [asset registry](Assets.md#add-a-new-asset-type) looks up manifest names without interning unknown input. Interning alone does not register a category.
