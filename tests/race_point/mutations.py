"""Function-scoped translation and binary64 rounding controls."""
from lisa_port_contract import mutate_statement
NAME='Race_TransformFourPoints'
def wrong(source):
 return mutate_statement(source,NAME,'view->scaled[i].x = rotated_x * scale + old_x.value;','old_x.value','old_z.value')
def spill(source):
 return mutate_statement(source,NAME,'double angle, local_x, local_z, rotated_x, rotated_z;','double angle, local_x, local_z, rotated_x, rotated_z','double angle, local_x, local_z; volatile double rotated_x, rotated_z')
