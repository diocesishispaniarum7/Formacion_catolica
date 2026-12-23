#pragma once

#include <QString>
#include <QStringList>

/// Traduccions de la interfície.
///
/// Els textos "canònics" del codi són en català (idioma original de
/// l'aplicació). Quan l'usuari tria l'espanyol, `tr()` retorna el text
/// traduït; amb el català retorna el text original. Els textos que no
/// figuren al diccionari es mostren tal qual.
namespace i18n {

/// Idiomes disponibles a la configuració.
QStringList languages();

/// Codi d'idioma per defecte ("es" o "ca").
QString defaultLanguage();

/// Normalitza un codi d'idioma; si no és conegut, retorna el per defecte.
QString normalize(const QString& language);

/// Tradueix `text` a l'idioma indicat.
QString tr(const QString& language, const QString& text);

}  // namespace i18n
