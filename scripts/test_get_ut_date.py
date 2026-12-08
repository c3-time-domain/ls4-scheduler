import sys
import subprocess
import datetime

from get_ut_date import get_now

now = get_now( None, None )
actualnow = datetime.datetime.now( tz=datetime.timezone.utc )
assert now.tzinfo == datetime.timezone.utc
assert actualnow >= now
assert actualnow <= now + datetime.timedelta( seconds=1 )

now = get_now( '2026-12-08T18:00', None )
assert now == datetime.datetime( 2026, 12, 8, 18, 0, 0, tzinfo=datetime.timezone.utc )
assert now.tzinfo == datetime.timezone.utc

now = get_now( None, '2026-12-08T18:00' )
assert now == datetime.datetime( 2026, 12, 8, 18, 0, 0 ).astimezone().astimezone( datetime.timezone.utc )
assert now.tzinfo == datetime.timezone.utc


now = get_now( None, '2026-12-08T18:00' )
assert now == datetime.datetime( 2026, 12, 8, 18, 0, 0 ).astimezone().astimezone( datetime.timezone.utc )
# This next one will test will fail if the local timezone is UTC
assert now != datetime.datetime( 2026, 12, 8, 18, 0, 0, tzinfo=datetime.timezone.utc )
assert now.tzinfo == datetime.timezone.utc

# NOTE : these test assume they're running on a machine with -8 ≤ time zone < 0 !!!!
argses = [
    { 'args': '--local-time 2026-12-07T15:00',
      'expected': '20261208'
     },
    { 'args': '--local-time 2026-12-07T15:00 local',
      'expected': '20261207'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-07T15:00',
      'expected': '20261208'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-07T15:00 local',
      'expected': '20261207'
     },

    { 'args': '--local-time 2026-12-07T23:59',
      'expected': '20261208'
     },
    { 'args': '--local-time 2026-12-07T23:59 local',
      'expected': '20261207'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-07T23:59',
      'expected': '20261208'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-07T23:59 local',
      'expected': '20261207'
     },

    { 'args': '--local-time 2026-12-08T00:01',
      'expected': '20261208'
     },
    { 'args': '--local-time 2026-12-08T00:01 local',
      'expected': '20261207'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T00:01',
      'expected': '20261209'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T00:01 local',
      'expected': '20261208'
     },

    { 'args': '--local-time 2026-12-08T08:59',
      'expected': '20261208'
     },
    { 'args': '--local-time 2026-12-08T08:59 local',
      'expected': '20261207'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T08:59',
      'expected': '20261209'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T08:59 local',
      'expected': '20261208'
     },

    { 'args': '--local-time 2026-12-08T09:01',
      'expected': '20261209'
     },
    { 'args': '--local-time 2026-12-08T09:01 local',
      'expected': '20261208'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T09:01',
      'expected': '20261209'
     },
    { 'args': '--fake-ut-date --local-time 2026-12-08T09:01 local',
      'expected': '20261208'
     }
]

fail = False
for argmess in argses:
    res = subprocess.run( f"./get_ut_date {argmess['args']}", shell=True, text=True, capture_output=True )
    if len(res.stderr) != 0:
        sys.stderr.write( f"ERROR: with argmess={argmess}, got error output: {res.stderr}\n" )
        fail = True
    elif res.stdout != f"{argmess['expected']}\n":
        sys.stderr.write( f"ERROR: with argmess={argmess}, got output {res.stdout}\n" )
        fail = True

if fail:
    sys.stderr.write( "TEST FAILED\n" )
else:
    sys.stderr.write( "Test passed\n" )
