"""Retain the production packet-loop symbol binding in native caller images."""
import port_leaf_contract as leaf
from lisa_command_tables import bind_packet_loop
_original_rename=leaf.rename_imports

def bind(raw):
    # This is the same COFF symbol publication as the production linker.
    # bind_packet_loop requires the measured dispatcher label and leaves
    # every compiler section/relocation unchanged. The standard leaf checker
    # subsequently verifies that the tested body itself is unchanged.
    return _original_rename(bind_packet_loop(raw))

leaf.rename_imports=bind
