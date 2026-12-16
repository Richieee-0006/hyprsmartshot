#!/usr/bin/env python3
"""
Unit tests for HyprSmartShot i18n & configuration.
Verifies JSON validity, key parity across languages and the default config.
"""

import json
import os
import unittest

REPO_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LOCALIZATION_DIR = os.path.join(REPO_DIR, "localization")
EN_JSON = os.path.join(LOCALIZATION_DIR, "en.json")
CS_JSON = os.path.join(LOCALIZATION_DIR, "cs.json")
CONFIG_JSON = os.path.join(REPO_DIR, "config", "hyprsmartshot", "config.json")

REQUIRED_KEYS = {
    "modeSmart",
    "modeScreen",
    "copy",
    "save",
    "pin",
    "annotate",
    "ocr",
    "cancel",
    "close",
    "hintConfirmed",
    "hintUnconfirmed",
    "tagGrid",
    "tagRow",
    "tagFloating",
    "tagWindow",
    "tagSlot",
    "tagItem",
    "tagPanel",
    "tagButton",
    "tagInput",
    "tagText",
    "tagParagraph",
    "tagScreen",
    "scrollHint",
    "copyTitle",
    "copyDesc",
    "saveTitle",
    "saveDesc",
    "pinTitle",
    "pinDesc",
    "fullscreenTitle",
    "fullscreenDesc",
    "annotateNotFoundTitle",
    "annotateNotFoundDesc",
    "ocrTitle",
    "ocrDesc",
    "ocrNoTextTitle",
    "ocrNoTextDesc",
    "ocrNotFoundTitle",
    "ocrNotFoundDesc",
    "aiDetect",
    "aiAction",
    "aiOcr",
    "aiDescribe",
    "settings",
    "tagAi",
    "aiDisabledTitle",
    "aiDisabledDesc",
    "aiDoneTitle",
    "aiDoneDesc",
    "aiFailTitle",
    "aiFailDesc",
    "ratePositive",
    "rateNegative"
}

class TestLocalization(unittest.TestCase):
    def test_en_json_valid_and_complete(self):
        self.assertTrue(os.path.isfile(EN_JSON), f"Missing {EN_JSON}")
        with open(EN_JSON, "r", encoding="utf-8") as f:
            data = json.load(f)
        for key in REQUIRED_KEYS:
            self.assertIn(key, data, f"Missing key '{key}' in en.json")
            self.assertTrue(isinstance(data[key], str) and len(data[key]) > 0, f"Key '{key}' is empty in en.json")

    def test_cs_json_valid_and_complete(self):
        self.assertTrue(os.path.isfile(CS_JSON), f"Missing {CS_JSON}")
        with open(CS_JSON, "r", encoding="utf-8") as f:
            data = json.load(f)
        for key in REQUIRED_KEYS:
            self.assertIn(key, data, f"Missing key '{key}' in cs.json")
            self.assertTrue(isinstance(data[key], str) and len(data[key]) > 0, f"Key '{key}' is empty in cs.json")

    def test_key_parity_between_en_and_cs(self):
        with open(EN_JSON, "r", encoding="utf-8") as f:
            en_data = json.load(f)
        with open(CS_JSON, "r", encoding="utf-8") as f:
            cs_data = json.load(f)
        self.assertEqual(set(en_data.keys()), set(cs_data.keys()), "en.json and cs.json must have identical keys")

    def test_default_config_json(self):
        self.assertTrue(os.path.isfile(CONFIG_JSON), f"Missing {CONFIG_JSON}")
        with open(CONFIG_JSON, "r", encoding="utf-8") as f:
            config = json.load(f)
        self.assertEqual(config.get("language"), "en", "Default language in bundled config.json must be 'en'")

    def test_all_bundled_languages_valid(self):
        for fname in os.listdir(LOCALIZATION_DIR):
            if fname.endswith(".json"):
                path = os.path.join(LOCALIZATION_DIR, fname)
                with open(path, "r", encoding="utf-8") as f:
                    data = json.load(f)
                self.assertIsInstance(data, dict, f"{fname} must be a JSON object")
                for k, v in data.items():
                    self.assertIn(k, REQUIRED_KEYS, f"Unexpected key '{k}' in {fname}")
                    self.assertTrue(isinstance(v, str) and len(v) > 0, f"Key '{k}' must be non-empty string in {fname}")

    def test_reference_languages_bundled(self):
        # Both en.json and cs.json reference languages must always be present
        self.assertTrue(os.path.isfile(EN_JSON), f"Missing {EN_JSON}")
        self.assertTrue(os.path.isfile(CS_JSON), f"Missing {CS_JSON}")
        # Only .json translation files are allowed in localization/ (no subdirectories or stray files)
        for item in os.listdir(LOCALIZATION_DIR):
            self.assertTrue(item.endswith(".json") and os.path.isfile(os.path.join(LOCALIZATION_DIR, item)),
                            f"Unexpected item in localization directory: {item}")


if __name__ == "__main__":
    unittest.main()
