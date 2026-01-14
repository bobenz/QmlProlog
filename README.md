# QmlProlog - SWI-Prolog QML Plugin

A Qt 6 QML plugin that integrates SWI-Prolog logic programming into QML applications, enabling reactive Prolog queries and dynamic knowledge base management.

## Features

- 🔄 **Reactive Property Binding** - Prolog query results automatically update QML properties
- ⚡ **Async Query Execution** - Non-blocking queries for responsive UIs
- 🎯 **Multiple Engines** - Create independent Prolog engine instances
- 📦 **Knowledge Base Management** - Load files, assert/retract facts dynamically
- 🔀 **Two Query Modes** - Fetch all solutions at once or iterate incrementally
- 🔧 **Type Conversion** - Seamless conversion between Prolog terms and QML types
- 🏷️ **Atom Distinction** - Explicit `'#atom'` syntax to distinguish atoms from strings

## Requirements

- Qt 6.2 or higher
- SWI-Prolog (tested with 9.2.9)
- CMake 3.21 or higher
- C++17 compiler

## Quick Start

### Installation

```bash
git clone <repository-url> QmlProlog
cd QmlProlog
mkdir build && cd build
cmake -DCMAKE_PREFIX_PATH=/opt/Qt/6.10.0/gcc_64 ..
make
```

### Basic Usage

```qml
import QtQuick
import QtQuick.Controls
import Prolog 1.0

ApplicationWindow {
    visible: true
    width: 400
    height: 300

    PrologEngine {
        id: engine
        Component.onCompleted: {
            initialize()
            consultString("likes(john, pizza). likes(mary, salad).")
        }
    }

    PrologQuery {
        id: query
        engine: engine
        name: "likes"
        arguments: ['#john', '$food']

        // Declare property for output variable
        property var food

        onFoodChanged: {
            console.log("John likes:", food)
        }
    }

    Button {
        text: "Query"
        onClicked: query.execute(true)
    }

    Text {
        text: "John likes: " + (query.food || "?")
    }
}
```

## Core Components

### PrologEngine

Central Prolog engine manager. Each instance is independent.

**Properties:**
- `initialized: bool` - Engine initialization status
- `lastError: string` - Last error message

**Methods:**
- `initialize(): bool` - Initialize the engine
- `shutdown()` - Shutdown the engine
- `consult(filePath: string): bool` - Load a Prolog file
- `consultString(code: string): bool` - Load Prolog code from string

**Example:**
```qml
PrologEngine {
    id: engine
    Component.onCompleted: {
        if (initialize()) {
            consult("rules.pl")
        }
    }
}
```

### PrologQuery

Main query interface with reactive property bindings.

**Properties:**
- `engine: PrologEngine` - Associated engine instance (defaults to first initialized engine if not set)
- `name: string` - Predicate name
- `arguments: list` - Query arguments (see Variable Binding below)
- `result: variant` - JSON array of all solutions
- `running: bool` - Query execution status
- `hasMore: bool` - More solutions available (incremental mode)
- `error: string` - Error message if query failed
- `notifyAll: bool` - When true, emit `complete(false)` after each solution in fetchAll mode (for progress tracking)

**Methods:**
- `execute(fetchAll: bool)` - Execute query (async)
  - `fetchAll=true`: Fetch all solutions at once
  - `fetchAll=false`: Fetch one solution, call `next()` for more
- `next()` - Fetch next solution (incremental mode)
- `cancel()` - Cancel query execution immediately
- `close()` - Close query and free resources

**Signals:**
- `complete(allFetched: bool)` - Query completed
- `solutionFound()` - New solution found
- `errorOccurred(error: string)` - Error occurred

**Example - Fetch All:**
```qml
PrologQuery {
    id: allQuery
    engine: engine
    name: "member"
    arguments: ['$item', [1, 2, 3]]

    property var item

    onComplete: function(allFetched) {
        console.log("All solutions:", JSON.stringify(result))
    }
}

Button {
    text: "Fetch All"
    onClicked: allQuery.execute(true)
}
```

**Example - Incremental:**
```qml
PrologQuery {
    id: incQuery
    engine: engine
    name: "person"
    arguments: ['$name', '$age']

    property var name
    property var age
}

Button {
    text: "First"
    onClicked: incQuery.execute(false)
}

Button {
    text: "Next"
    enabled: incQuery.hasMore
    onClicked: incQuery.next()
}
```

### PrologKnowledgeBase

Dynamic knowledge base management.

**Properties:**
- `engine: PrologEngine` - Associated engine instance (defaults to first initialized engine if not set)

**Methods:**
- `loadFile(path: string): bool` - Load Prolog file
- `loadString(code: string): bool` - Load Prolog code
- `assertFact(fact: string, module: string = ""): bool` - Add fact
- `retractFact(fact: string, module: string = ""): bool` - Remove fact
- `retractAll(functor: string, arity: int): bool` - Remove all matching facts
- `listPredicates(module: string = ""): list` - List all predicates
- `createModule(name: string): bool` - Create module

**Signals:**
- `errorOccurred(error: string)` - Error occurred
- `fileLoaded(path: string)` - File loaded successfully

**Example:**
```qml
PrologKnowledgeBase {
    id: kb
    engine: engine

    Component.onCompleted: {
        loadFile("facts.pl")
        assertFact("likes(bob, coffee)")
    }
}

Button {
    text: "Add Fact"
    onClicked: kb.assertFact("person(alice, 30)")
}

Button {
    text: "Remove All"
    onClicked: kb.retractAll("person", 2)
}
```

## Variable Binding Syntax

### Output Variables: `'$variableName'`

Use `'$'` prefix to denote output variables that will bind to QML properties.

**IMPORTANT:** Property names must be **lowercase** in QML.

```qml
PrologQuery {
    name: "member"
    arguments: ['$x', [1, 2, 3]]  // $x is output variable

    property var x  // Must declare property (lowercase!)

    onXChanged: {
        console.log("x =", x)
    }
}
```

### Multiple Output Variables

```qml
PrologQuery {
    name: "person"
    arguments: ['$name', '$age']

    property var name
    property var age

    onNameChanged: console.log("Name:", name)
    onAgeChanged: console.log("Age:", age)
}
```

### Input Values

Values without `'$'` prefix are input arguments:

```qml
PrologQuery {
    name: "likes"
    arguments: ['#john', '$what']  // john is input, what is output

    property var what
}
```

## Type Conversion

### QML → Prolog

| QML Type | Syntax | Prolog Type |
|----------|--------|-------------|
| Number (int) | `42` | Integer: `42` |
| Number (float) | `3.14` | Float: `3.14` |
| String | `"hello"` | String: `"hello"` |
| Atom | `'#atom'` or `{atom: "atom"}` | Atom: `atom` |
| Array | `[1, 2, 3]` | List: `[1,2,3]` |
| Variable | `'$varName'` | Variable: `_` |

### Prolog → QML

| Prolog Type | QML Type | Example |
|-------------|----------|---------|
| Integer | Number | `42` |
| Float | Number | `3.14` |
| String | String | `"hello"` |
| Atom | String with `'#'` prefix | `'#john'` |
| List | Array | `[1, 2, 3]` |
| Compound | Object | `{_functor: "f", _args: [...]}` |

### Atom Syntax

Two equivalent syntaxes for atoms:

```qml
// Recommended: # prefix
arguments: ['#john', '#pizza']

// Alternative: object notation
arguments: [{atom: "john"}, {atom: "pizza"}]
```

Both represent Prolog atoms, not strings. Atoms are returned with `'#'` prefix: `'#john'`, `'#pizza'`.

## Examples

### Example 1: Simple Member Query

```qml
PrologEngine {
    id: engine
    Component.onCompleted: {
        initialize()
        consultString("member(X, [H|_]) :- X = H. member(X, [_|T]) :- member(X, T).")
    }
}

PrologQuery {
    id: query
    engine: engine
    name: "member"
    arguments: ['$x', [10, 20, 30]]

    property var x

    onComplete: {
        console.log("Results:", JSON.stringify(result))
        // Output: [{"x":10}, {"x":20}, {"x":30}]
    }
}

Button {
    text: "Find All Members"
    onClicked: query.execute(true)
}
```

### Example 2: Dynamic Facts

```qml
PrologEngine {
    id: engine
    Component.onCompleted: initialize()
}

PrologKnowledgeBase {
    id: kb
    engine: engine
}

TextField {
    id: nameInput
    placeholderText: "Person name"
}

TextField {
    id: ageInput
    placeholderText: "Age"
}

Button {
    text: "Add Person"
    onClicked: {
        var fact = "person(" + nameInput.text + ", " + ageInput.text + ")"
        kb.assertFact(fact)
    }
}

PrologQuery {
    id: personQuery
    engine: engine
    name: "person"
    arguments: ['$name', '$age']

    property var name
    property var age
}

Button {
    text: "List People"
    onClicked: personQuery.execute(true)
}

ListView {
    model: {
        try {
            var results = JSON.parse(JSON.stringify(personQuery.result))
            return results
        } catch (e) {
            return []
        }
    }

    delegate: Text {
        text: modelData.name + " (" + modelData.age + ")"
    }
}
```

### Example 3: Incremental Search

```qml
PrologEngine {
    id: engine
    Component.onCompleted: {
        initialize()
        consultString(`
            color(red).
            color(green).
            color(blue).
            color(yellow).
        `)
    }
}

PrologQuery {
    id: colorQuery
    engine: engine
    name: "color"
    arguments: ['$c']

    property var c

    onCChanged: {
        // Remove '#' prefix to get atom name
        colorList.append({color: c.substring(1)})
    }
}

ListModel {
    id: colorList
}

Column {
    Button {
        text: "Start"
        onClicked: {
            colorList.clear()
            colorQuery.execute(false)
        }
    }

    Button {
        text: "Next"
        enabled: colorQuery.hasMore
        onClicked: colorQuery.next()
    }

    ListView {
        model: colorList
        delegate: Text { text: color }
    }
}
```

## Multiple Engines

Create independent Prolog contexts:

```qml
// Engine for main logic
PrologEngine {
    id: mainEngine
    Component.onCompleted: {
        initialize()
        consult("main_rules.pl")
    }
}

// Engine for background processing
PrologEngine {
    id: bgEngine
    Component.onCompleted: {
        initialize()
        consult("background_rules.pl")
    }
}

PrologQuery {
    engine: mainEngine  // Uses main engine
    name: "compute"
    arguments: ['$result', someInput]
}

PrologQuery {
    engine: bgEngine  // Uses background engine
    name: "analyze"
    arguments: ['$data', otherInput]
}
```

## Common Patterns

### Pattern 1: Reactive Data Binding

```qml
PrologQuery {
    id: priceQuery
    engine: engine
    name: "price"
    arguments: [selectedProduct, '$cost']

    property var cost
}

Text {
    // Automatically updates when cost changes
    text: "Price: $" + (priceQuery.cost || "0")
}
```

### Pattern 2: Result Accumulation

```qml
PrologQuery {
    id: allResults
    engine: engine
    name: "solution"
    arguments: ['$x']

    property var x

    onComplete: {
        // Access all solutions as JSON array
        var results = JSON.parse(JSON.stringify(result))
        for (var i = 0; i < results.length; i++) {
            console.log("Solution", i, ":", results[i].x)
        }
    }
}
```

### Pattern 3: Conditional Queries

```qml
Button {
    text: "Search"
    onClicked: {
        searchQuery.arguments = ['$name', filterInput.text]
        searchQuery.execute(true)
    }
}
```

### Pattern 4: Progress Tracking

```qml
PrologQuery {
    id: progressQuery
    engine: engine
    name: "large_dataset"
    arguments: ['$item']
    notifyAll: true  // Enable progress notifications

    property var item
    property int solutionCount: 0

    onSolutionFound: {
        solutionCount++
    }

    onComplete: function(allFetched) {
        if (allFetched) {
            console.log("Completed! Found", solutionCount, "solutions")
        } else {
            // Progress update
            progressBar.value = solutionCount
        }
    }
}

Button {
    text: "Process Large Dataset"
    onClicked: {
        progressQuery.solutionCount = 0
        progressQuery.execute(true)
    }
}

ProgressBar {
    id: progressBar
    from: 0
    to: 1000
}
```

### Pattern 5: Cancellation

```qml
PrologQuery {
    id: longQuery
    engine: engine
    name: "expensive_computation"
    arguments: ['$result']

    property var result
}

Row {
    Button {
        text: "Start"
        enabled: !longQuery.running
        onClicked: longQuery.execute(true)
    }

    Button {
        text: "Cancel"
        enabled: longQuery.running
        onClicked: longQuery.cancel()
    }
}
```

### Pattern 6: Default Engine (Simplified Setup)

```qml
// When you only have one engine, no need to set it explicitly
PrologEngine {
    id: engine
    Component.onCompleted: {
        initialize()
        consultString("likes(john, pizza).")
    }
}

PrologQuery {
    // No need to set engine property - uses default automatically
    name: "likes"
    arguments: ['#john', '$food']
    property var food
}

PrologKnowledgeBase {
    // Also uses default engine automatically
    Component.onCompleted: {
        assertFact("person(alice, 30)")
    }
}
```

## Error Handling

```qml
PrologQuery {
    id: query
    engine: engine
    name: "risky_predicate"
    arguments: ['$result']

    property var result

    onErrorOccurred: function(error) {
        console.error("Query failed:", error)
        errorDialog.text = error
        errorDialog.open()
    }
}

Dialog {
    id: errorDialog
    property string text
    title: "Prolog Error"
    Label { text: errorDialog.text }
}
```

## Building Examples

```bash
cd build
make basic_query_example
./examples/basic_query/basic_query_example
```

## Architecture Notes

### Event Loop Execution

Queries execute asynchronously using `QTimer::singleShot(0)` for non-blocking behavior. This provides UI responsiveness without the complexity of true worker threads.

### Property Updates

The QMetaProperty system is used to update QML-declared properties dynamically. Only properties explicitly declared in QML (matching variable names) will be updated.

### Result Accumulation

The `result` property accumulates ALL solutions as a JSON array, while individual properties only hold the last value. Use `result` when you need access to all solutions.

## Testing

Run the test suite:

```bash
cd build
ctest
```

Individual tests:

```bash
./tests/unit/test_basic          # Basic type conversion tests
./tests/unit/test_query          # Query execution tests
./tests/unit/test_knowledgebase  # KB management tests
```

## Troubleshooting

### "Engine not initialized"
Ensure you call `initialize()` on the PrologEngine before using it:
```qml
Component.onCompleted: engine.initialize()
```

### "Property names cannot begin with an upper case letter"
QML requires lowercase property names. Use `property var x`, not `property var X`.

### Properties not updating
Make sure:
1. Property is declared in QML with matching name (without `$`)
2. Variable in arguments has `$` prefix
3. Property name is lowercase

### "No engine set"
Set the `engine` property on PrologQuery/PrologKnowledgeBase:
```qml
PrologQuery {
    engine: engine  // Don't forget!
    name: "member"
    arguments: ['$x', [1,2,3]]
}
```

## Implementation Status

### ✅ Phase 1: Foundation Setup - **COMPLETE**
- CMake build system with FindSWIPL.cmake module
- PrologEngine with multi-instance support
- TypeConverter with bidirectional conversion and `'#atom'` syntax
- Comprehensive C++ test suite (all tests passing)

### ✅ Phase 2: Core Query Functionality - **COMPLETE**
- Async query execution with event loop
- QMetaProperty-based property updates
- Two execution modes (fetchAll vs incremental)
- Result accumulation in JSON format
- QML example application

### ✅ Phase 3: Knowledge Base Management - **COMPLETE**
- assertFact() and retractFact() with module support
- retractAll() with arity-based term construction
- listPredicates() using current_predicate/1
- createModule() for module creation
- Comprehensive test suite

### ✅ Phase 4: Usability Enhancements - **COMPLETE**
- Default engine support (automatic engine selection for single-engine apps)
- Query cancellation with cancel() method
- Progress tracking with notifyAll property
- Enhanced documentation with new usage patterns

### 🔮 Future Enhancements
- True worker thread support for CPU-intensive queries
- Read-only property enforcement for output variables
- Additional examples (complex data, async queries)
- Enhanced error messages and debugging support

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
│   ├── qmlprologengine.cpp
│   ├── qmlprologquery.cpp
│   ├── qmlprologknowledgebase.cpp
│   ├── qmlprologtypeconverter.cpp
│   └── qmlprologasyncworker.cpp
├── tests/unit/                    # Unit tests
│   ├── test_basic.cpp
│   ├── test_query.cpp
│   └── test_knowledgebase.cpp
└── examples/                      # Example applications
    └── basic_query/               # Basic query example
```

## License

[Your license here]

## Contributing

Contributions are welcome! Please follow standard Qt/C++ coding conventions and ensure all tests pass before submitting PRs.

## Credits

Built with:
- [SWI-Prolog](https://www.swi-prolog.org/) - Logic programming engine
- [Qt Framework](https://www.qt.io/) - Cross-platform application framework
