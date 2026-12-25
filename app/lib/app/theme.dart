import 'package:flutter/material.dart';

class AppTheme {
  static const TextStyle tabularNumber = TextStyle(
    fontFeatures: [FontFeature.tabularFigures()],
  );

  static ThemeData dark() {
    const scheme = ColorScheme.dark(
      primary: Color(0xFF60A5FA),
      onPrimary: Color(0xFF0A1628),
      surface: Color(0xFF171A21),
      onSurface: Color(0xFFF3F4F6),
      onSurfaceVariant: Color(0xFFB6BCC8),
      outline: Color(0xFF2E3440),
      error: Color(0xFFF87171),
      onError: Color(0xFF1F0909),
      surfaceContainerHighest: Color(0xFF222631),
    );
    return ThemeData(
      useMaterial3: true,
      brightness: Brightness.dark,
      colorScheme: scheme,
      scaffoldBackgroundColor: const Color(0xFF0F1115),
      cardTheme: const CardThemeData(
        color: Color(0xFF171A21),
        elevation: 0,
        margin: EdgeInsets.zero,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.all(Radius.circular(10)),
          side: BorderSide(color: Color(0xFF2E3440)),
        ),
      ),
    );
  }

  static ThemeData light() {
    const scheme = ColorScheme.light(
      primary: Color(0xFF1D4ED8),
      onPrimary: Colors.white,
      surface: Colors.white,
      onSurface: Color(0xFF111827),
      onSurfaceVariant: Color(0xFF4B5563),
      outline: Color(0xFFD1D5DB),
      error: Color(0xFFB91C1C),
      onError: Colors.white,
      surfaceContainerHighest: Color(0xFFE5E7EB),
    );
    return ThemeData(
      useMaterial3: true,
      brightness: Brightness.light,
      colorScheme: scheme,
      scaffoldBackgroundColor: const Color(0xFFF6F7F9),
      cardTheme: const CardThemeData(
        color: Colors.white,
        elevation: 0,
        margin: EdgeInsets.zero,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.all(Radius.circular(10)),
          side: BorderSide(color: Color(0xFFD1D5DB)),
        ),
      ),
    );
  }
}
