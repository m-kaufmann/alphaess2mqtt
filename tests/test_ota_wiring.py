"""Reject the original OTA/manifest shared-deadline regression in generated code."""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from check_ota_clients import verify

GOOD = """
gateway_firmware_update->set_request_parent(manifest);
gateway_firmware_update->set_ota_parent(ota);
ota->set_parent(binary);
manifest->set_timeout(15000);
binary->set_timeout(120000);
manifest->set_verify_ssl(true);
binary->set_verify_ssl(true);
gateway_firmware_update->set_update_interval(4294967295UL);
"""


class OtaWiringTests(unittest.TestCase):
    def test_isolated_bounded_https_clients(self):
        self.assertEqual(verify(GOOD), (15000, 120000))

    def test_original_shared_short_deadline_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "separate HTTP clients"):
            verify(GOOD.replace("ota->set_parent(binary)", "ota->set_parent(manifest)"))
        with self.assertRaisesRegex(ValueError, "Unsafe HTTP deadlines"):
            verify(GOOD.replace("binary->set_timeout(120000)", "binary->set_timeout(15000)"))

    def test_tls_and_user_control_are_required(self):
        for bad in [GOOD.replace("binary->set_verify_ssl(true)", "binary->set_verify_ssl(false)"),
                    GOOD.replace("4294967295UL", "60000")]:
            with self.assertRaises(ValueError):
                verify(bad)
