"""Function-scoped algorithmic errors and premature binary64 rounding."""
from lisa_port_contract import mutate_statement

def wrong(source,symbol):
 if symbol=='Race_UpdateVehicleCamera':return mutate_statement(source,symbol,'racer->event_2f8 = 10;','10','11')
 assert symbol=='Race_UpdateCameraSmoothing'
 return mutate_statement(source,symbol,'raw_zoom = scaled_time * (numerator / racer->scale_148) * factor.value;','factor.value','-factor.value')

def spill(source,symbol):
 if symbol=='Race_UpdateVehicleCamera':
  source=mutate_statement(source,symbol,'int32_t gap;','int32_t gap','int32_t gap; volatile double finish_product')
  return mutate_statement(source,symbol,'if (!((double)gap * g_raceCameraFinishDelay + racer->finish_time >= g_raceTime553090))','(double)gap * g_raceCameraFinishDelay','(finish_product = (double)gap * g_raceCameraFinishDelay, finish_product)')
 assert symbol=='Race_UpdateCameraSmoothing'
 old='zero_or_unordered = raw_zoom == g_raceSmoothingZero; delta.value = raw_zoom;'
 new='delta.value = raw_zoom; zero_or_unordered = delta.value == g_raceSmoothingZero;'
 return mutate_statement(source,symbol,old,old,new)

def filter_spill(source,symbol):
 assert symbol=='Race_UpdateCameraSmoothing'
 return mutate_statement(source,symbol,'double numerator, scaled_time, raw_zoom, filter_step, response;','double numerator, scaled_time, raw_zoom, filter_step, response','double numerator, scaled_time, raw_zoom, response; volatile double filter_step')
