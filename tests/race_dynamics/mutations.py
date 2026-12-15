"""Function-scoped algorithmic and forced-binary64 controls for the two leaves."""
from lisa_port_contract import mutate_statement

def spill(source,symbol):
 if symbol=='sub_00423EA0':
  source=mutate_statement(source,symbol,'uint32_t offset = (uint32_t)index * sizeof(RaceDynamicsRacerView);','uint32_t offset','volatile double threshold; uint32_t offset')
  return mutate_statement(source,symbol,'if (racer->ground_y + g_raceDynamicsLandingMargin > racer->y && racer->airborne == 1)',
      'racer->ground_y + g_raceDynamicsLandingMargin','(threshold = racer->ground_y + g_raceDynamicsLandingMargin, threshold)')
 assert symbol=='sub_00423F00'
 return mutate_statement(source,symbol,'double increment;','double','volatile double')

def wrong(source,symbol):
 if symbol=='sub_00423EA0':return mutate_statement(source,symbol,'racer->landing_impact = 1;','1','2')
 assert symbol=='sub_00423F00'
 return mutate_statement(source,symbol,'camera->z = increment + camera->z;','increment','-increment')
