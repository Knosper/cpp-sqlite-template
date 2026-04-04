# Coding Guidelines

## 1. Core Principles
- **Single Responsibility**: Each function does exactly one thing
- **Small Units**: ≤ 30 LOC (≤ 40 for algorithmic complexity)
- **Deterministic**: No hidden side-effects
- **Readability** over cleverness

## 2. Function Structure
```cpp
ReturnType function_name(Type a, Type b) {
    if (!valid(a)) return error;          // Guard clauses first
    auto result = compute(a, b);          // Linear logic
    return result;
}
```

**Rules:**
- Max 3 parameters (use Struct/DTO otherwise)
- ≤ 2 nesting levels

## 3. Naming
| Element | Style | Example |
|---------|-------|---------|
| Function | snake_case | `compact_sstables` |
| Class | PascalCase | `MemTable` |
| Variable | snake_case | `key_size` |
| Constant | UPPER_CASE | `MAX_LEVEL` |