import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Prolog 1.0

ApplicationWindow {
    visible: true
    width: 600
    height: 400
    title: "QmlProlog Basic Query Example"

    PrologEngine {
        id: engine
        Component.onCompleted: {
            initialize()
            consultString("member(1, [1,2,3,4,5]). member(2, [1,2,3,4,5]). member(3, [1,2,3,4,5]). member(4, [1,2,3,4,5]). member(5, [1,2,3,4,5]).")
            consultString("likes(john, #pizza). likes(john, #pasta). likes(mary, #salad). likes(mary, #pizza).")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 15

        Label {
            text: "QmlProlog Query Examples"
            font.pointSize: 16
            font.bold: true
        }

        // Example 1: Fetch All Members
        GroupBox {
            title: "Example 1: Fetch All Solutions"
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                PrologQuery {
                    id: memberQuery
                    engine: engine
                    name: "member"
                    arguments: ['$x', [1, 2, 3, 4, 5]]

                    // Declare property explicitly - matches $x variable
                    property var x

                    onComplete: function(allFetched) {
                        console.log("Member query complete. All fetched:", allFetched)
                        console.log("Result JSON:", JSON.stringify(result))
                    }

                    onXChanged: {
                        console.log("x changed to:", x)
                    }
                }

                Label {
                    text: "Query: member(X, [1,2,3,4,5])"
                    font.italic: true
                }

                Button {
                    text: "Execute (Fetch All)"
                    enabled: !memberQuery.running
                    onClicked: memberQuery.execute(true)
                }

                Label {
                    text: "Last result: " + (memberQuery.x !== undefined ? memberQuery.x : "none")
                    font.bold: true
                }

                Label {
                    text: "Status: " + (memberQuery.running ? "Running..." : "Idle")
                }
            }
        }

        // Example 2: Incremental Query
        GroupBox {
            title: "Example 2: Incremental Fetching"
            Layout.fillWidth: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                PrologQuery {
                    id: likesQuery
                    engine: engine
                    name: "likes"
                    arguments: ['#john', '$what']

                    // Declare property for $what variable
                    property var what

                    onComplete: function(allFetched) {
                        if (allFetched) {
                            console.log("No more solutions")
                        } else {
                            console.log("Solution found, more available")
                        }
                    }

                    onWhatChanged: {
                        console.log("John likes:", what)
                    }
                }

                Label {
                    text: "Query: likes(john, What)"
                    font.italic: true
                }

                RowLayout {
                    Button {
                        text: "First Solution"
                        enabled: !likesQuery.running
                        onClicked: likesQuery.execute(false)
                    }

                    Button {
                        text: "Next Solution"
                        enabled: !likesQuery.running && likesQuery.hasMore
                        onClicked: likesQuery.next()
                    }
                }

                Label {
                    text: "John likes: " + (likesQuery.what !== undefined ? likesQuery.what : "?")
                    font.bold: true
                }

                Label {
                    text: "More solutions: " + (likesQuery.hasMore ? "Yes" : "No")
                }
            }
        }

        // Example 3: Result Accumulation
        GroupBox {
            title: "Example 3: Result Accumulation"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                PrologQuery {
                    id: allLikesQuery
                    engine: engine
                    name: "likes"
                    arguments: ['$person', '$food']

                    property var person
                    property var food

                    onComplete: {
                        console.log("All likes fetched")
                        var results = JSON.parse(JSON.stringify(result))
                        resultList.clear()
                        for (var i = 0; i < results.length; i++) {
                            resultList.append({
                                "person": results[i].person,
                                "food": results[i].food
                            })
                        }
                    }
                }

                Label {
                    text: "Query: likes(Person, Food)"
                    font.italic: true
                }

                Button {
                    text: "Fetch All Likes"
                    enabled: !allLikesQuery.running
                    onClicked: allLikesQuery.execute(true)
                }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    ListView {
                        model: ListModel {
                            id: resultList
                        }

                        delegate: Label {
                            text: model.person + " likes " + model.food
                            padding: 5
                        }
                    }
                }
            }
        }
    }
}
