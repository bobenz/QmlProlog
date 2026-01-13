#ifndef QMLPROLOGTYPECONVERTER_H
#define QMLPROLOGTYPECONVERTER_H

#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <QJsonValue>
#include <QJsonObject>
#include <QJsonArray>

// Include SWI-Prolog C++ wrapper header
#include <SWI-cpp2.h>

// Use PlTerm from global namespace (SWI-Prolog doesn't use Pl:: namespace)
using PlTerm = ::PlTerm;
using PlAtom = ::PlAtom;

namespace QmlProlog {

/**
 * @brief Utility class for bidirectional type conversion between Prolog terms and QVariant
 *
 * Handles conversion between:
 * - Prolog terms <-> QVariant
 * - Prolog terms <-> JSON
 *
 * Atom vs String convention:
 * - QML string "hello" -> Prolog string "hello"
 * - QML string '#atom' -> Prolog atom atom (hash prefix for atoms)
 * - QML object {atom: "value"} -> Prolog atom value (alternative syntax, still supported)
 * - Prolog atom hello -> QML string '#hello' (hash prefix)
 * - Prolog string "hello" -> QML string "hello"
 *
 * Variable binding convention:
 * - QML string '$X' -> Prolog unbound variable (dollar prefix for variables)
 */
class TypeConverter
{
public:
    // Prolog -> QVariant conversion
    static QVariant termToVariant(const PlTerm& term);
    static QVariantList listToVariantList(const PlTerm& term);
    static QVariantMap compoundToVariantMap(const PlTerm& term);
    static QVariantMap dictToVariantMap(const PlTerm& term);

    // QVariant -> Prolog conversion
    static void variantToTerm(const QVariant& variant, PlTerm& term);
    static void variantListToList(const QVariantList& list, PlTerm& term);
    static void variantMapToCompound(const QVariantMap& map, const QString& functor, PlTerm& term);

    // JSON support
    static QJsonValue termToJson(const PlTerm& term);
    static void jsonToTerm(const QJsonValue& json, PlTerm& term);

    // Utility methods
    static QString termToString(const PlTerm& term);
    static bool isVariable(const PlTerm& term);
    static bool isAtomWrapper(const QVariant& variant);
    static QString extractAtom(const QVariant& variant);
    static QVariant createAtomWrapper(const QString& atomName);

private:
    // Internal conversion helpers
    static QVariant atomToVariant(const PlTerm& term);
    static QVariant numberToVariant(const PlTerm& term);
    static QVariant stringToVariant(const PlTerm& term);
    static QVariant compoundToVariant(const PlTerm& term);
};

} // namespace QmlProlog

#endif // QMLPROLOGTYPECONVERTER_H
