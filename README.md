# QmlProlog - SWI-Prolog QML Wrapper Plugin

A Qt 6 QML plugin that integrates SWI-Prolog with QML applications, enabling declarative logic programming in QML.

## Features

- **Multiple Engine Support**: Create multiple independent Prolog engine instances
- **Reactive Property Binding**: Automatic QML properties for Prolog query variables
- **Variable Binding Syntax**: Use `'$varName'` to denote output variables
- **Async Query Support**: Non-blocking queries for responsive UIs
- **Type Conversion**: Seamless conversion between Prolog terms, JSON, and QVariant
- **Atom Distinction**: Explicit `{atom: "value"}` wrapper to differentiate from strings

## Requirements

- Qt 6.2 or later
- SWI-Prolog 9.x (system-wide installation)
- CMake 3.21 or later
- C++17 compiler

## Building

```bash
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64 ..
make -j4
```

## Installation

```bash
sudo make install
```

## QML API

### PrologEngine

Creates an independent Prolog engine instance:

```qml
import Prolog 1.0

PrologEngine {
    id: engine
    Component.onCompleted: {
        initialize()
        consult("rules.pl")
    }
}
```

### PrologQuery

Execute Prolog queries with reactive property bindings:

```qml
PrologQuery {
    id: query
    engine: engine
    name: "member"
    arguments: ['$result', [1, 2, 3, 4, 5]]

    // 'result' property auto-created and reactive!
    onResultChanged: {
        console.log("Current result:", result)
    }
}

Text {
    text: "Result: " + query.result
}

Button {
    text: "Next"
    enabled: query.hasMore
    onClicked: query.next()  // Updates query.result automatically
}
```

### Query with Atoms

```qml
PrologQuery {
    engine: engine
    name: "likes"
    arguments: ['#john', '$what']  // Use '#' prefix for atoms

    onWhatChanged: {
        // 'what' will be like '#pizza', '#pasta', etc.
        console.log("John likes:", what.substring(1))  // Remove '#' to get atom name
    }
}
```

### Multiple Variables

```qml
PrologQuery {
    engine: engine
    name: "person"
    arguments: ['$name', '$age']

    // 'name' and 'age' properties auto-created
}

Column {
    Text {
        // name will be like '#alice', '#bob', etc.
        text: "Name: " + (personQuery.name ? personQuery.name.substring(1) : "")
    }
    Text {
        text: "Age: " + personQuery.age
    }
    Button {
        text: "Next Person"
        enabled: personQuery.hasMore
        onClicked: personQuery.next()
    }
}
```

### PrologKnowledgeBase

Manage Prolog knowledge base:

```qml
PrologKnowledgeBase {
    id: kb
    engine: engine

    Component.onCompleted: {
        kb.loadFile("facts.pl")
        kb.assertFact("likes(john, pizza)")
        kb.retractFact("likes(mary, pasta)")
    }
}
```

## Type Conversion

| Prolog Type | QML → Prolog | Prolog → QML |
|-------------|--------------|--------------|
| Integer | Number | int64 |
| Float | Number | double |
| Atom | `'#value'` or `{atom: "value"}` | `'#value'` |
| String | String (default) | QString |
| List | Array | QVariantList |
| Compound | - | QVariantMap |
| Variable | `'$varName'` | Property |

### Variable Binding Convention

- Use `'$variableName'` in arguments to indicate output variables
- Results are accessible as properties on the query object
- Example: `arguments: ['$X', [1,2,3]]` creates a reactive `X` property

### Atom vs String

**Primary Syntax** (recommended):
- QML string `"hello"` → Prolog string `"hello"`
- QML string `'#atom'` → Prolog atom `atom` (hash prefix)
- Prolog atom `hello` → QML string `'#hello'` (hash prefix)
- Prolog string `"hello"` → QML string `"hello"`

**Alternative Syntax** (still supported for compatibility):
- QML object `{atom: "value"}` → Prolog atom `value`

**Why use `'#'` prefix?**
- More concise than `{atom: "value"}`
- Consistent with the `'$'` prefix for variables
- Easy to parse and understand in QML code

## Current Status

**Phase 1 Complete** ✅
- Directory structure created
- CMake build system with FindSWIPL module
- QmlPrologEngine with multi-instance support
- QmlPrologTypeConverter (basic Prolog↔QVariant conversion)
- Stub implementations for Query, KnowledgeBase, and AsyncWorker

**Next Steps** (Phase 2):
- Implement synchronous query execution
- Add `$variable` argument parsing
- Implement dynamic property creation
- Create basic QML example

## Project Structure

```
QmlProlog/
├── CMakeLists.txt                 # Root build configuration
├── cmake/FindSWIPL.cmake          # SWI-Prolog finder
├── include/qmlprolog/             # Public headers
│   ├── qmlprologengine.h
│   ├── qmlprologquery.h
│   ├── qmlprologknowledgebase.h
│   ├── qmlprologtypeconverter.h
│   └── qmlprologasyncworker.h
├── src/                           # Implementation files
└── examples/                      # Example applications
```

## License

TBD

## Contributing

TBD
