"""Live MySQL smoke/integration test. Run only against a new disposable schema.
Requires a mysql CLI and a MySQL 8 server. Credentials are read from the environment.
"""
import os, pathlib, subprocess, sys
app = str(pathlib.Path(sys.argv[1]).resolve())
name = os.environ['HMS_MYSQL_DB']
assert name.startswith('hms_test_'), 'Use a disposable schema named hms_test_*'
env = os.environ.copy()
env['MYSQL_PWD'] = env.get('HMS_MYSQL_PASSWORD', '')
cli = ['mysql','--protocol=TCP','-h',env.get('HMS_MYSQL_HOST','127.0.0.1'),'-P',env.get('HMS_MYSQL_PORT','3306'),'-u',env.get('HMS_MYSQL_USER','hms_app'),'-N','-B',name]
def query(sql):
    return subprocess.check_output(cli+['-e',sql],env=env,text=True).strip()
assert query('SHOW TABLES') == '', 'Test schema must be empty'
def run(lines):
    p=subprocess.run([app],input='\n'.join(lines)+'\n',text=True,capture_output=True,env=env,timeout=60)
    assert p.returncode==0,p.stdout+p.stderr
    return p.stdout
def expect(out,*messages):
    for m in messages: assert m in out,(m,out)
p1=['Demo Patient','25','1','3','9000000001','Demo address','','Fever','9000000002']
p2=['Demo Patient Two','22','2','7','9000000003','Demo address','','','9000000004']
login=['admin','TestAdmin123']
out=run(['TestAdmin123','TestAdmin123','TestReception123','TestReception123',*login,
    '1',*p1,'1',*p2,'2','4','1',*p1,'7','Demo Doctor','Cardiology','900','09:00','17:00','1',
    '9','1','1','2027-01-10','10:00','9','2','1','2027-01-10','10:00','9','1','2','2027-01-10','10:00',
    '11','1','2027-01-11','11:00','12','1','9','1','1','2027-01-11','11:00','0','n'])
expect(out,'Patient registered. ID: 1','B+','Patient updated.','Doctor added.','Appointment booked.','UNIQUE constraint failed','Appointment rescheduled.','Appointment cancelled.')
active=query("SELECT id FROM appointments WHERE status='Booked'")
active_bill=query(f'SELECT id FROM bills WHERE appointment_id={int(active)}')
out=run([*login,'13',active,'16','1','2','2027-01-11','16','2','2','2027-01-11','0','n'])
expect(out,'Appointment completed.','Patient admitted.','No free beds.')
admission=query('SELECT id FROM admissions WHERE discharged IS NULL')
out=run([*login,'17',admission,'2027-01-13','19','1','Blood test','350','21',active_bill,'20','22','0','n'])
expect(out,'Room bill: INR 5000','Treatment bill added.','Bill marked paid.','Paid total')
assert query('SELECT amount,status FROM bills ORDER BY id')=='500\tVoid\n500\tPaid\n5000\tUnpaid\n350\tUnpaid'
assert query('SELECT COUNT(*) FROM patients')=='2'
out=run(['receptionist','wrong','receptionist','TestReception123','5','7','2','0','n'])
expect(out,'Invalid login.','Admin access required.','Demo Patient')
assert out.count('Admin access required.')==2
print('PASS: MySQL persistence, authentication, patient management, conflicts, appointments, room capacity, billing, permissions.')
