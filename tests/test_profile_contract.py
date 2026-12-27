"""Check the cross-language numeric sensor index contract used by ESPHome."""
import ast
from pathlib import Path
import re
import unittest


class ProfileContract(unittest.TestCase):
    def test_codegen_sensor_indices_match_cpp(self):
        root=Path(__file__).resolve().parents[1]/'components/alphaess_gateway'
        tree=ast.parse((root/'__init__.py').read_text())
        definition=next(n for n in tree.body if isinstance(n,ast.Assign) and
                        any(isinstance(t,ast.Name) and t.id=='ALPHA_FIELDS' for t in n.targets))
        codegen=list(ast.literal_eval(definition.value))
        names=re.findall(r'"([a-z0-9_]+)"',(root/'alpha_profile.h').read_text().split('NAMES{')[1].split('};')[0])
        self.assertEqual(codegen,names)
