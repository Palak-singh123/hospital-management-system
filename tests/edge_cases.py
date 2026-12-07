"""Independent regression checks using disposable databases only."""
import pathlib, sqlite3, subprocess, sys, tempfile
app = str(pathlib.Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory() as temp:
    db = pathlib.Path(temp) / 'edge.sqlite3'
    def run(lines, code=0):
        p = subprocess.run([app,str(db)],input='\n'.join(lines)+'\n',text=True,capture_output=True,timeout=45)
        assert p.returncode == code, p.stdout+p.stderr
        return p.stdout+p.stderr
    def query(sql):
        with sqlite3.connect(db) as c: return c.execute(sql).fetchall()
    def expect(out,*values):
        for value in values: assert value in out,(value,out)
    expect(run(['Short'],1),'Password too short.')
    assert query('select count(*) from users') == [(0,)]
    expect(run(['TestAdmin123','TestAdmin123','TestReception123','Different'],1),'Passwords do not match.')
    assert query('select count(*) from users') == [(0,)]
    setup=['TestAdmin123','TestAdmin123','TestReception123','TestReception123','admin','TestAdmin123']
    patient=['Demo Patient','25','2','5','9000000001','Demo address','','','9000000002']
    expect(run(setup+['99','1','Bad age','121','1','Bad phone','25','1','3','abc','1',*patient,'2','9','1','1','2027-02-29','9','1','1','2028-02-29','25:00','9','1','1','2028-02-29','10:00','21','1','12','1','16','1','1','2028-02-29','16','1','2','2028-02-29','17','1','2028-02-29','21','999','0','n']), 'Number out of range.','Enter 10-15 digits','Patient registered. ID: 1','Female','AB+','Invalid date.','Invalid time.','Paid bill: cancellation','UNIQUE constraint failed','Room bill: INR 1000','Record not found or action not permitted.')
    assert query('select count(*) from patients')==[(1,)]
    assert query('select status from appointments')==[('Booked',)]
    assert query('select amount,status from bills order by id')==[(500,'Paid'),(1000,'Unpaid')]
    expect(run(['admin','wrong','admin','wrong','admin','wrong'],1),'Invalid login.')
    expect(run(['admin','TestAdmin123','2','14','22','0','n']),'Demo Patient','Free beds','Paid total')
    assert query('pragma integrity_check') == [('ok',)]
    assert query('pragma foreign_key_check') == []
    print('PASS: first-launch rollback, invalid menu/age/phone/date/time, leap date, paid cancellation guard, duplicate admission, same-day billing, missing records, failed logins, restart persistence, database integrity and foreign keys.')
