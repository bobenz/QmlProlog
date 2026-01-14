# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build Commands

### Initial Setup
```bash
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH=/opt/Qt/6.10.0/gcc_64 ..
make
```

### Build with Tests
```bash
cmake -DCMAKE_PREFIX_PATH=/opt/Qt/6.10.0/gcc_64 -DBUILD_TESTS=ON ..
make
```

### Running Tests
```bash
# Run all tests
ctest

# Run individual test suites
./tests/unit/test_basic          # Type conversion tests
./tests/unit/test_query          # Query execution tests
./tests/unit/test_knowledgebase  # Knowledge base management tests
```

### Building Examples
```bash
# Examples build by default (BUILD_EXAMPLES=ON)
make basic_query_example
./examples/basic_query/basic_query_example
```

## Architecture Overview

### Multi-Engine System with Thread Safety

The plugin uses `PL_create_engine()` to support multiple independent Prolog contexts. Each `PrologEngine` instance maintains:
- Its own `PL_engine_t` handle for isolated Prolog state
- A per-engine `QMutex` for thread-safe access
- A static global mutex `s_globalMutex` for protecting global Prolog initialization

**Critical threading constraint**: While multiple engines can coexist, SWI-Prolog's C API is not fully thread-safe for concurrent queries. The current implementation uses `QThread` for async execution but queries still execute in the main Prolog context. True parallel query execution across multiple engines would require engine-specific thread attachment via `PL_set_engine()`.

### Async Query Execution Model

Queries use a **nested worker class pattern** (`PrologQuery::QueryWorker`):
- `QueryWorker` is a private nested `QThread` subclass defined in [qmlprologquery.cpp](src/qmlprologquery.cpp)
- Worker thread communicates back via Qt signals: `solutionFound()`, `complete()`, `error()`
- Main thread updates QML properties via `QMetaProperty::write()` on signal reception
- Async execution is initiated via `QTimer::singleShot(0)` to yield to the event loop

**Two query modes**:
1. **Fetch-all mode** (`execute(true)`): Worker calls `PlQuery::next_solution()` in a loop until exhausted
2. **Incremental mode** (`execute(false)`): Worker fetches one solution, then stops. Subsequent `next()` calls spawn new workers for additional solutions.

### Property Binding System

Variable binding uses a **convention-based system**:
- QML arguments with `'$variableName'` prefix are marked as output variables
- `parseVariables()` extracts variable names and argument indices at query setup
- After each solution, `updateQmlProperties()` uses `QMetaObject::property()` to find matching properties
- Properties are updated via `QMetaProperty::write()`, triggering QML's change notification system

**Critical constraint**: Property names MUST be lowercase in QML (Qt requirement). The variable name extractor removes the `$` prefix and lowercases the name before property lookup.

### Type Conversion System

Bidirectional conversion in [qmlprologtypeconverter.cpp](src/qmlprologtypeconverter.cpp):

**QML → Prolog**:
- Strings starting with `'#'` → Prolog atoms (e.g., `'#john'` → `john`)
- Strings starting with `'$'` → Unbound Prolog variables
- Objects with `{atom: "name"}` → Prolog atoms (legacy syntax)
- Numbers → Prolog integers/floats
- QVariantList → Prolog lists
- QVariantMap → Prolog compound terms

**Prolog → QML**:
- Atoms → Strings with `'#'` prefix (e.g., `john` → `'#john'`)
- Strings → Plain QML strings
- Lists → QVariantList
- Compound terms → QVariantMap with `_functor` and `_args` keys
- Dicts → QVariantMap preserving key-value structure

### Knowledge Base Management

`PrologKnowledgeBase` provides runtime fact/rule manipulation:
- `assertFact()` / `retractFact()`: Use `PlCall()` to invoke `asserta/1` and `retract/1`
- `retractAll()`: Constructs a term with specified functor/arity, then calls `retractall/1`
- `listPredicates()`: Queries `current_predicate/1` to enumerate defined predicates
- Module support: Operations can target specific modules via `module:predicate` syntax

All operations execute synchronously in the main thread - there's no async worker for KB modifications.

## File Organization

```
include/qmlprolog/          # Public headers
├── qmlprologengine.h       # PrologEngine - multi-instance engine manager
├── qmlprologquery.h        # PrologQuery - async query with property binding
├── qmlprologknowledgebase.h # PrologKnowledgeBase - runtime KB modification
├── qmlprologtypeconverter.h # TypeConverter - bidirectional type conversion
└── qmlprologasyncworker.h  # PrologAsyncWorker - unused async infrastructure

src/                        # Implementations (.cpp files mirror headers)

tests/unit/                 # C++ unit tests (not QML tests)
├── test_basic.cpp          # Tests TypeConverter and basic engine operations
├── test_query.cpp          # Tests PrologQuery execution modes
└── test_knowledgebase.cpp  # Tests KB management operations

examples/basic_query/       # QML application demonstrating all features
└── main.qml               # Complete example with engine, queries, KB management

cmake/FindSWIPL.cmake      # CMake module for locating SWI-Prolog installation
```

## Key Implementation Details

### CMake Build System

- Uses `qt_add_qml_module()` to create the `Prolog 1.0` QML module
- `FindSWIPL.cmake` searches standard SWI-Prolog install paths and supports pkg-config
- Tests link against source files directly (not the QML module) to avoid QML engine initialization
- Qt 6.2+ required for QML module support
- C++17 required for `std::vector` and SWI-Prolog's C++17 headers

### Result Accumulation Strategy

`PrologQuery` maintains two result representations:
1. **Individual properties**: Hold the LAST solution's value for each variable (reactive binding)
2. **`result` property**: QVariantList accumulating ALL solutions as QVariantMap objects (JSON-serializable)

Access pattern: Use property change handlers for reactive updates, use `result` in `onComplete()` for batch processing.

### Engine Lifecycle

- First engine created calls `PL_initialise()` with default args (tracked via static `s_mainEngineInitialized`)
- Subsequent engines call `PL_create_engine()` for independent contexts
- `shutdown()` calls `PL_destroy_engine()` for secondary engines
- Main engine cleanup calls `PL_cleanup()` on app exit

### Module System Integration

Queries can target specific Prolog modules:
```qml
PrologQuery {
    module: "my_module"  // Translates to my_module:predicate_name
    name: "predicate_name"
}
```

`PrologKnowledgeBase` supports module-scoped assertions/retractions via the optional `module` parameter.

## Development Patterns

### Adding New QML Components

1. Add QML_ELEMENT macro to class definition
2. Register namespace in CMakeLists.txt via `qt_add_qml_module()`
3. Header must be listed in SOURCES section for MOC processing
4. New properties require Q_PROPERTY + NOTIFY signal

### Extending Type Conversion

Modify [qmlprologtypeconverter.cpp](src/qmlprologtypeconverter.cpp):
- Add case to `TypeConverter::variantToTerm()` for QML→Prolog
- Add case to `TypeConverter::termToVariant()` for Prolog→QML
- Update tests in [test_basic.cpp](tests/unit/test_basic.cpp)

### Adding Query Features

Query execution logic is split:
- Variable parsing/property updates: [qmlprologquery.cpp](src/qmlprologquery.cpp) main class
- Prolog API interaction: `PrologQuery::QueryWorker` nested class (same file)
- Worker must signal back to main thread for all state changes (thread boundary)

## Common Pitfalls

1. **QML property case sensitivity**: Always use lowercase property names (Qt requirement)
2. **Engine initialization**: Call `initialize()` before any queries/KB operations
3. **Worker thread lifetime**: Workers auto-delete via `QThread::finished()` signal. Don't manually delete.
4. **Prolog API thread safety**: Avoid concurrent Prolog calls without mutex protection
5. **PlTerm lifetime**: Keep `PlTerm_var` objects alive for entire query duration (stack allocation in worker)
6. **Module syntax**: Module prefix uses `:` not `.` (e.g., `user:member` not `user.member`)

## Testing Strategy

Unit tests use direct C++ instantiation without QML engine:
- Test files link source `.cpp` files directly
- No QML runtime overhead
- Focus on core functionality: type conversion, engine management, query execution

Example applications test QML integration:
- Load plugin via `import Prolog 1.0`
- Test reactive property binding
- Validate UI responsiveness with async queries
