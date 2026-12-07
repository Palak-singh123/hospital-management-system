import pathlib, sqlite3, subprocess, sys, tempfile
app = str(pathlib.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as temp:
    db = pathlib.Path(temp) / 'test.sqlite3'
    def run(lines):
        p = subprocess.run([app, str(db)], input='\n'.join(lines)+'\n', text=True, capture_output=True, timeout=30)
        assert p.returncode == 0, p.stdout + p.stderr
        return p.stdout
    def expect(output, *messages):
        for message in messages:
            assert message in output, (message, output)
    def query(sql):
        with sqlite3.connect(db) as conn:
            return conn.execute(sql).fetchall()
    patient = ['Rahul Sharma','25','1','3','9876543210','Lucknow','None','Fever','9876543211']
    p2 = ['Ananya Test','22','2','7','9876543212','Lucknow','','','9876543213']
    out = run(['AdminPass123','AdminPass123','ReceptionPass123','ReceptionPass123','admin','AdminPass123',
               '1',*patient,'1',*p2,'2','3','1','1','3','2','Rahul','4','1',*patient,
               '7','Dr. Demo','Cardiology','1000','09:00','18:00','1',
               '8','3','Dr. Demo','Cardiology','1100','09:00','18:00','1',
               '9','1','1','2027-01-10','10:00',
               '9','2','1','2027-01-10','10:00',
               '9','1','2','2027-01-10','10:00',
               '9','1','1','2027-01-10','18:00',
               '11','1','2027-01-11','11:00','10','12','1',
               '9','1','1','2027-01-11','11:00','13','2',
               '15','301','ICU','1','4000','14',
               '16','1','2','2027-01-11','16','2','2','2027-01-11',
               '16','1','1','2027-01-11','17','1','2027-01-10',
               '17','1','2027-01-13','18','14',
               '19','1','Blood test','350','20','21','2','22',
               '5','1','DELETE','5','2','DELETE','0','n'])
    expect(out,'Patient registered. ID: 1','Male','B+','Patient updated.','Doctor added. ID: 3','Doctor updated.',
           'Appointment booked. ID: 1','UNIQUE constraint failed','Doctor unavailable','Appointment rescheduled.',
           'Appointment cancelled.','Appointment completed.','Room added. ID: 3','Patient admitted.','No free beds.',
           'Discharge cannot precede admission','Room bill: INR 5000','Treatment bill added.','Bill marked paid.',
           'FOREIGN KEY constraint failed','Patient deleted.')
    assert query('select name,gender,blood from patients') == [('Rahul Sharma','Male','B+')]
    assert query('select status from appointments order by id') == [('Cancelled',),('Completed',)]
    assert query('select amount,status from bills order by id') == [(500,'Void'),(500,'Paid'),(5000,'Unpaid'),(350,'Unpaid')]
    out=run(['receptionist','wrong','receptionist','ReceptionPass123','2','5','7','8','15','22','23','receptionist','ReceptionPass123','NewReception123','NewReception123','0','n'])
    expect(out,'Invalid login.','Rahul Sharma','Admin access required.','Password changed.')
    assert out.count('Admin access required.')==4
    out=run(['receptionist','NewReception123','2','0','n'])
    expect(out,'Logged in as receptionist','Rahul Sharma')
    assert query('select count(*) from users where length(hash)=64 and length(salt)=32')==[(2,)]
    print('PASS: registration, all patient fields, CRUD/search, doctor updates, conflicts, reschedule, cancellation, completion, admission capacity, discharge billing, payment, persistence, RBAC, login and password change.')
