"""ADT interrupt-parent conversion tests."""
import struct
import unittest

from .devicetree import FdtNode, hardware_properties, root_volume
from .util import Error


def cells(*values):
    return struct.pack('>' + 'I' * len(values), *values)


class RootVolumeTests(unittest.TestCase):
    profile = {'root': {'os_volume_uuid': 'C14D385C-1CEA-4BB7-A6CB-67A37F310C92'}}

    def test_profile_volume_is_used_when_the_payload_declares_none(self):
        self.assertEqual(root_volume(self.profile, {}), 'C14D385C-1CEA-4BB7-A6CB-67A37F310C92')

    def test_matching_override_passes(self):
        declared = {'root_match_volume_uuid': 'c14d385c-1cea-4bb7-a6cb-67a37f310c92'}
        self.assertEqual(root_volume(self.profile, declared), 'C14D385C-1CEA-4BB7-A6CB-67A37F310C92')

    def test_override_from_another_build_is_rejected(self):
        declared = {'root_match_volume_uuid': '04769D26-2CA0-4825-B443-E2E5F88300F2'}
        with self.assertRaises(Error):
            root_volume(self.profile, declared)


class InterruptParentTests(unittest.TestCase):
    def setUp(self):
        self.root = FdtNode('device-tree', properties={'interrupt-parent': cells(1)})
        self.intc = FdtNode('intc', parent=self.root, properties={
            'phandle': cells(1),
            '#interrupt-cells': cells(3),
            'interrupt-controller': b'',
            'interrupts': cells(1, 9, 4),
        })
        self.peripheral = FdtNode('dev', parent=self.root, properties={
            'interrupts': cells(0, 5, 4),
        })
        self.handles = {1: self.intc}

    def test_phandle_is_emitted_as_aapl_phandle(self):
        properties = dict(hardware_properties(self.intc, self.handles))
        self.assertEqual(properties['AAPL,phandle'], struct.pack('<I', 1))
        self.assertNotIn('phandle', properties)

    def test_interrupt_parent_resolves_for_controller_and_peripheral(self):
        controller = dict(hardware_properties(self.intc, self.handles))
        peripheral = dict(hardware_properties(self.peripheral, self.handles))
        self.assertEqual(controller['interrupt-parent'], struct.pack('<I', 1))
        self.assertEqual(peripheral['interrupt-parent'], struct.pack('<I', 1))
        self.assertEqual(peripheral['interrupts'], struct.pack('<3I', 0, 5, 4))

    def test_unresolved_interrupt_parent_is_rejected(self):
        self.root.properties['interrupt-parent'] = cells(2)
        with self.assertRaisesRegex(Error, 'interrupt provider or specifier is invalid'):
            hardware_properties(self.peripheral, self.handles)


if __name__ == '__main__':
    unittest.main()
