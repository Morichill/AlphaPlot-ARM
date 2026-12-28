/***************************************************************************
    File                 : MyParser.cpp
    Project              : AlphaPlot
    --------------------------------------------------------------------
    Copyright            : (C) 2006 by Ion Vasilief, Tilman Benkert
    Email (use @ for *)  : ion_vasilief*yahoo.fr, thzs*gmx.net
    Description          : Parser class based on muParser

 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *  This program is free software; you can redistribute it and/or modify   *
 *  it under the terms of the GNU General Public License as published by   *
 *  the Free Software Foundation; either version 3 of the License, or      *
 *  (at your option) any later version.                                    *
 *                                                                         *
 *  This program is distributed in the hope that it will be useful,        *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of         *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          *
 *  GNU General Public License for more details.                           *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the Free Software           *
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor,                    *
 *   Boston, MA  02110-1301  USA                                           *
 *                                                                         *
 ***************************************************************************/
#include "MyParser.h"

#include <QCoreApplication>
#include <QLocale>
#include <QSettings>

MyParser::MyParser() : Parser() {
  configureLocale(*this);
  DefineConst("pi", M_PI);
  DefineConst("Pi", M_PI);
  DefineConst("PI", M_PI);

  DefineFun("bessel_j0", bessel_J0);
  DefineFun("bessel_j1", bessel_J1);
  DefineFun("bessel_jn", bessel_Jn);
  DefineFun("bessel_y0", bessel_Y0);
  DefineFun("bessel_y1", bessel_Y1);
  DefineFun("bessel_yn", bessel_Yn);
  DefineFun("beta", beta);
  DefineFun("erf", erf);
  DefineFun("erfc", erfc);
  DefineFun("erfz", erfz);
  DefineFun("erfq", erfq);
  DefineFun("gamma", gamma);
  DefineFun("gammaln", gammaln);
  DefineFun("hazard", hazard);
}

void MyParser::configureLocale(mu::Parser &parser) {
  const QSettings settings;
  const QLocale systemLocale = QLocale::system();
  const QString saved = settings.value("General/Locale", systemLocale.name()).toString();
  const QLocale locale = saved == systemLocale.name() ? systemLocale : QLocale(saved);

  const QString decimal = locale.decimalPoint();
  const QString grouping = locale.groupSeparator();
  const char decimalSeparator = decimal.isEmpty() ? '.' : decimal.at(0).toLatin1();
  const char groupSeparator = grouping.isEmpty() ? '\0' : grouping.at(0).toLatin1();
  const char argumentSeparator = decimalSeparator == ',' ? ';' : ',';
  const bool useGrouping = settings.value("General/LocaleUseGroupSeparator", true).toBool();
  parser.SetDecSep(decimalSeparator ? decimalSeparator : '.');
  parser.SetArgSep(argumentSeparator);
  parser.SetThousandsSep(useGrouping && groupSeparator != argumentSeparator
                             ? groupSeparator
                             : '\0');
}

QStringList MyParser::functionsList() {
  QStringList l;
  l << "abs()"
    << "acos()"
    << "acosh()"
    << "asin()"
    << "asinh()"
    << "atan()";
  l << "atanh()"
    << "avg(,)"
    << "bessel_j0()"
    << "bessel_j1()"
    << "bessel_jn(,)";
  l << "bessel_y0()"
    << "bessel_y1()"
    << "bessel_yn(,)"
    << "beta(,)";
  l << "cos()"
    << "cosh()"
    << "erf()"
    << "erfc()"
    << "erfz()"
    << "erfq()";
  l << "exp()"
    << "gamma()"
    << "gammaln()"
    << "hazard()";
  l << "if( , , )"
    << "ln()"
    << "log()"
    << "log2()"
    << "min()"
    << "max()";
  l << "rint()"
    << "sign()"
    << "sin()"
    << "sinh()"
    << "sqrt()"
    << "tan()"
    << "tanh()";
  return l;
}

QString MyParser::explainFunction(int index) {
  struct HelpEntry {
    const char *signature;
    const char *description;
  };

  static const HelpEntry help[] = {
      {"abs(x):",
       QT_TRANSLATE_NOOP("MyParser", "Absolute value of x.")},
      {"acos(x):",
       QT_TRANSLATE_NOOP("MyParser", "Inverse cos function.")},
      {"acosh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic inverse cos function.")},
      {"asin(x):",
       QT_TRANSLATE_NOOP("MyParser", "Inverse sin function.")},
      {"asinh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic inverse sin function.")},
      {"atan(x):",
       QT_TRANSLATE_NOOP("MyParser", "Inverse tan function.")},
      {"atanh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic inverse tan function.")},
      {"avg(x,y,...):",
       QT_TRANSLATE_NOOP("MyParser", "Mean value of all arguments.")},
      {"bessel_j0(x):",
       QT_TRANSLATE_NOOP("MyParser", "Regular cylindrical Bessel function of zeroth order, J_0(x).")},
      {"bessel_j1(x):",
       QT_TRANSLATE_NOOP("MyParser", "Regular cylindrical Bessel function of first order, J_1(x).")},
      {"bessel_jn(double x, int n):",
       QT_TRANSLATE_NOOP("MyParser", "Regular cylindrical Bessel function of order n, J_n(x).")},
      {"bessel_y0(x):",
       QT_TRANSLATE_NOOP("MyParser", "Irregular cylindrical Bessel function of zeroth order, Y_0(x), for x>0.")},
      {"bessel_y1(x):",
       QT_TRANSLATE_NOOP("MyParser", "Irregular cylindrical Bessel function of first order, Y_1(x), for x>0.")},
      {"bessel_yn(double x, int n):",
       QT_TRANSLATE_NOOP("MyParser", "Irregular cylindrical Bessel function of order n, Y_n(x), for x>0.")},
      {"beta (a,b):",
       QT_TRANSLATE_NOOP("MyParser", "Computes the Beta Function, B(a,b) = Gamma(a)*Gamma(b)/Gamma(a+b) for a > 0, b > 0.")},
      {"cos (x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate cosine.")},
      {"cosh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic cos function.")},
      {"erf(x):",
       QT_TRANSLATE_NOOP("MyParser", "The error function.")},
      {"erfc(x):",
       QT_TRANSLATE_NOOP("MyParser", "Complementary error function erfc(x) = 1 - erf(x).")},
      {"erfz(x):",
       QT_TRANSLATE_NOOP("MyParser", "The Gaussian probability density function Z(x).")},
      {"erfq(x):",
       QT_TRANSLATE_NOOP("MyParser", "The upper tail of the Gaussian probability function Q(x).")},
      {"exp(x):",
       QT_TRANSLATE_NOOP("MyParser", "Exponential function: e raised to the power of x.")},
      {"gamma(x):",
       QT_TRANSLATE_NOOP("MyParser", "Computes the Gamma function for x other than zero or a negative integer.")},
      {"gammaln(x):",
       QT_TRANSLATE_NOOP("MyParser", "Computes the logarithm of the Gamma function for x other than zero or a negative integer. For x < 0, returns log(|Gamma(x)|).")},
      {"hazard(x):",
       QT_TRANSLATE_NOOP("MyParser", "Computes the hazard function for the normal distribution h(x) = erfz(x)/erfq(x).")},
      {"if(e1, e2, e3):",
       QT_TRANSLATE_NOOP("MyParser", "if e1 then e2 else e3.")},
      {"ln(x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate natural logarithm.")},
      {"log(x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate decimal logarithm.")},
      {"log2(x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate the logarithm to the base 2.")},
      {"min(x,y,...):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate minimum of all arguments.")},
      {"max(x,y,...):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate maximum of all arguments.")},
      {"rint(x):",
       QT_TRANSLATE_NOOP("MyParser", "Round to nearest integer.")},
      {"sign(x):",
       QT_TRANSLATE_NOOP("MyParser", "Sign function: -1 if x < 0, 0 if x = 0, and 1 if x > 0.")},
      {"sin(x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate sine.")},
      {"sinh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic sin function.")},
      {"sqrt(x):",
       QT_TRANSLATE_NOOP("MyParser", "Square root function.")},
      {"tan(x):",
       QT_TRANSLATE_NOOP("MyParser", "Calculate tangent function.")},
      {"tanh(x):",
       QT_TRANSLATE_NOOP("MyParser", "Hyperbolic tan function.")},
  };

  if (index < 0 || index >= static_cast<int>(sizeof(help) / sizeof(help[0])))
    return {};

  const HelpEntry &entry = help[index];
  return QString::fromLatin1(entry.signature) + '\n' +
         QCoreApplication::translate("MyParser", entry.description);
}
