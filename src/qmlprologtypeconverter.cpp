#include "qmlprolog/qmlprologtypeconverter.h"
#include <SWI-cpp2.h>
#include <QDebug>

namespace QmlProlog {

// Prolog -> QVariant conversion

QVariant TypeConverter::termToVariant(const PlTerm& term)
{
    try {
        if (term.is_variable()) {
            return QVariant(); // null for unbound variables
        }
        else if (term.is_integer()) {
            return QVariant::fromValue(term.as_int64_t());
        }
        else if (term.is_float()) {
            return QVariant::fromValue(term.as_double());
        }
        else if (term.is_string()) {
            return stringToVariant(term);
        }
        else if (term.is_atom()) {
            return atomToVariant(term);
        }
        else if (term.is_list()) {
            return listToVariantList(term);
        }
        else if (term.is_dict()) {
            return dictToVariantMap(term);
        }
        else if (term.is_compound()) {
            return compoundToVariant(term);
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Prolog exception in termToVariant:" << QString::fromStdString(ex.as_string());
    }

    return QVariant();
}

QVariant TypeConverter::atomToVariant(const PlTerm& term)
{
    try {
        PlAtom atom = term.as_atom();
        QString atomName = QString::fromStdString(atom.as_string());
        // Use '#' prefix for atoms in QML
        return QString("#") + atomName;
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting atom:" << QString::fromStdString(ex.as_string());
        return QVariant();
    }
}

QVariant TypeConverter::stringToVariant(const PlTerm& term)
{
    try {
        return QString::fromStdString(term.as_string());
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting string:" << QString::fromStdString(ex.as_string());
        return QVariant();
    }
}

QVariant TypeConverter::numberToVariant(const PlTerm& term)
{
    try {
        if (term.is_integer()) {
            return QVariant::fromValue(term.as_int64_t());
        } else if (term.is_float()) {
            return QVariant::fromValue(term.as_double());
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting number:" << QString::fromStdString(ex.as_string());
    }
    return QVariant();
}

QVariantList TypeConverter::listToVariantList(const PlTerm& term)
{
    QVariantList result;

    try {
        PlTerm_tail tail(term);
        PlTerm_var elem;

        while (tail.next(elem)) {
            result.append(termToVariant(elem));
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting list:" << QString::fromStdString(ex.as_string());
    }

    return result;
}

QVariant TypeConverter::compoundToVariant(const PlTerm& term)
{
    try {
        PlAtom functor_atom(PlAtom(""));  // Initialize with empty atom
        size_t arity = 0;

        if (term.get_name_arity(&functor_atom, &arity)) {
            QVariantMap map;
            QString functorName = QString::fromStdString(functor_atom.as_string());

            map["_functor"] = functorName;
            map["_arity"] = static_cast<int>(arity);

            QVariantList args;
            for (size_t i = 1; i <= arity; ++i) {
                PlTerm arg = term[i];
                args.append(termToVariant(arg));
            }
            map["_args"] = args;

            return map;
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting compound:" << QString::fromStdString(ex.as_string());
    }

    return QVariant();
}

QVariantMap TypeConverter::dictToVariantMap(const PlTerm& term)
{
    QVariantMap result;

    try {
        // SWI-Prolog dicts can be iterated
        // For now, convert to compound representation
        // TODO: Implement proper dict iteration
        return compoundToVariantMap(term);
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting dict:" << QString::fromStdString(ex.as_string());
    }

    return result;
}

QVariantMap TypeConverter::compoundToVariantMap(const PlTerm& term)
{
    QVariantMap result;

    try {
        PlAtom functor_atom(PlAtom(""));  // Initialize with empty atom
        size_t arity = 0;

        if (term.get_name_arity(&functor_atom, &arity)) {
            QString functorName = QString::fromStdString(functor_atom.as_string());

            result["_functor"] = functorName;
            result["_arity"] = static_cast<int>(arity);

            QVariantList args;
            for (size_t i = 1; i <= arity; ++i) {
                PlTerm arg = term[i];
                args.append(termToVariant(arg));
            }
            result["_args"] = args;
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Exception in compoundToVariantMap:" << QString::fromStdString(ex.as_string());
    }

    return result;
}

// QVariant -> Prolog conversion

void TypeConverter::variantToTerm(const QVariant& variant, PlTerm& term)
{
    switch (variant.userType()) {
        case QMetaType::Bool:
            term.put_bool(variant.toBool());
            break;

        case QMetaType::Int:
        case QMetaType::LongLong:
            term.put_int64(variant.toLongLong());
            break;

        case QMetaType::UInt:
        case QMetaType::ULongLong:
            term.put_int64(static_cast<int64_t>(variant.toULongLong()));
            break;

        case QMetaType::Double:
        case QMetaType::Float:
            term.put_float(variant.toDouble());
            break;

        case QMetaType::QString:
            {
                QString str = variant.toString();
                if (str.startsWith('$')) {
                    // Variable placeholder (e.g., '$X')
                    term = PlTerm_var();
                } else if (str.startsWith('#')) {
                    // Atom with hash prefix (e.g., '#atom')
                    QString atomName = str.mid(1);  // Remove the '#' prefix
                    term = PlTerm_atom(PlAtom(atomName.toStdString()));
                } else {
                    // Regular string -> Prolog string
                    term = PlTerm_string(str.toStdString());
                }
            }
            break;

        case QMetaType::QVariantList:
            variantListToList(variant.toList(), term);
            break;

        case QMetaType::QVariantMap:
            {
                QVariantMap map = variant.toMap();
                // Check if it's an atom wrapper
                if (isAtomWrapper(variant)) {
                    QString atomName = extractAtom(variant);
                    term = PlTerm_atom(PlAtom(atomName.toStdString()));
                } else if (map.contains("_functor") && map.contains("_args")) {
                    // Compound term
                    QString functor = map["_functor"].toString();
                    variantMapToCompound(map, functor, term);
                } else {
                    // Generic map - not directly convertible
                    qWarning() << "Cannot convert generic QVariantMap to Prolog term";
                    term = PlTerm_var();
                }
            }
            break;

        default:
            qWarning() << "Unsupported QVariant type:" << variant.typeName();
            term = PlTerm_var();
            break;
    }
}

void TypeConverter::variantListToList(const QVariantList& list, PlTerm& term)
{
    try {
        if (list.isEmpty()) {
            term.unify_term(PlTerm_atom(PlAtom("[]")));
            return;
        }

        // Convert each element first
        std::vector<PlTerm> elements;
        for (const QVariant& item : list) {
            PlTerm_var elem;
            variantToTerm(item, elem);
            elements.push_back(elem);
        }

        // Build list using PlTerm_tail
        PlTerm_var listTerm;
        PlTerm_tail tail(listTerm);

        for (const PlTerm& elem : elements) {
            if (!tail.append(elem)) {
                qWarning() << "Failed to append element to list";
                term.unify_term(PlTerm_var());
                return;
            }
        }

        if (!tail.close()) {
            qWarning() << "Failed to close list";
            term.unify_term(PlTerm_var());
            return;
        }

        term.unify_term(listTerm);
    }
    catch (const PlException& ex) {
        qWarning() << "Exception creating list:" << QString::fromStdString(ex.as_string());
        term.unify_term(PlTerm_var());
    }
}

void TypeConverter::variantMapToCompound(const QVariantMap& map, const QString& functor, PlTerm& term)
{
    try {
        QVariantList args = map["_args"].toList();

        if (args.isEmpty()) {
            // Atom
            term.unify_term(PlTerm_atom(PlAtom(functor.toStdString())));
        } else {
            // Create PlTermv and populate it
            PlTermv plArgs(args.size());
            for (size_t i = 0; i < static_cast<size_t>(args.size()); ++i) {
                PlTerm_var argTerm;
                variantToTerm(args[i], argTerm);
                plArgs[i].unify_term(argTerm);
            }

            term.unify_term(PlCompound(functor.toStdString(), plArgs));
        }
    }
    catch (const PlException& ex) {
        qWarning() << "Exception creating compound:" << QString::fromStdString(ex.as_string());
        term = PlTerm_var();
    }
}

// JSON support

QJsonValue TypeConverter::termToJson(const PlTerm& term)
{
    QVariant var = termToVariant(term);
    return QJsonValue::fromVariant(var);
}

void TypeConverter::jsonToTerm(const QJsonValue& json, PlTerm& term)
{
    QVariant var = json.toVariant();
    variantToTerm(var, term);
}

// Utility methods

QString TypeConverter::termToString(const PlTerm& term)
{
    try {
        return QString::fromStdString(term.as_string());
    }
    catch (const PlException& ex) {
        qWarning() << "Exception converting term to string:" << QString::fromStdString(ex.as_string());
        return QString();
    }
}

bool TypeConverter::isVariable(const PlTerm& term)
{
    return term.is_variable();
}

bool TypeConverter::isAtomWrapper(const QVariant& variant)
{
    // Support both formats:
    // 1. String with '#' prefix: '#atom'
    // 2. Map with 'atom' key: {atom: "value"}
    if (variant.userType() == QMetaType::QString) {
        return variant.toString().startsWith('#');
    }
    if (variant.userType() == QMetaType::QVariantMap) {
        QVariantMap map = variant.toMap();
        return map.contains("atom") && map.size() == 1;
    }
    return false;
}

QString TypeConverter::extractAtom(const QVariant& variant)
{
    if (variant.userType() == QMetaType::QString) {
        QString str = variant.toString();
        if (str.startsWith('#')) {
            return str.mid(1);  // Remove '#' prefix
        }
    }
    if (isAtomWrapper(variant) && variant.userType() == QMetaType::QVariantMap) {
        return variant.toMap()["atom"].toString();
    }
    return QString();
}

QVariant TypeConverter::createAtomWrapper(const QString& atomName)
{
    // Use '#' prefix format as primary representation
    return QString("#") + atomName;
}

} // namespace QmlProlog
