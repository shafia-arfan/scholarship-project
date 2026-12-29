-- =====================================================================
--  SCHOLARSHIP AND FINANCIAL AID RECORDS DATABASE
--  MySQL 8.0.16+  |  Run in MySQL Workbench (Execute All)
--  Matches the C++ backend: database scholarship_db, table students
--
--  WARNING: this script DELETES any existing scholarship_db first.
-- =====================================================================

DROP DATABASE IF EXISTS scholarship_db;
CREATE DATABASE scholarship_db CHARACTER SET utf8mb4;
USE scholarship_db;

-- ---------------- 1. TABLES ----------------

-- Column names are the ones used in student_manager.cpp
CREATE TABLE students (
    student_id     INT PRIMARY KEY,
    name           VARCHAR(100)  NOT NULL,
    email          VARCHAR(150)  NOT NULL UNIQUE,
    department     VARCHAR(100)  NOT NULL,
    semester       INT           NOT NULL CHECK (semester BETWEEN 1 AND 8),
    cgpa           DECIMAL(3,2)  NOT NULL CHECK (cgpa BETWEEN 0 AND 4),
    family_income  DECIMAL(12,2) NOT NULL CHECK (family_income >= 0),
    created_at     TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE academic_records (
    record_id     INT AUTO_INCREMENT PRIMARY KEY,
    student_id    INT NOT NULL,
    semester      INT NOT NULL CHECK (semester BETWEEN 1 AND 8),
    sgpa          DECIMAL(3,2) NOT NULL CHECK (sgpa BETWEEN 0 AND 4),
    credit_hours  INT NOT NULL CHECK (credit_hours > 0),
    UNIQUE (student_id, semester),
    FOREIGN KEY (student_id) REFERENCES students(student_id) ON DELETE CASCADE
);

CREATE TABLE scholarship_categories (
    category_id    INT AUTO_INCREMENT PRIMARY KEY,
    category_name  VARCHAR(80) NOT NULL UNIQUE,
    description    VARCHAR(255)
);

-- Each scholarship carries its own eligibility criteria
CREATE TABLE scholarships (
    scholarship_id     INT AUTO_INCREMENT PRIMARY KEY,
    category_id        INT NOT NULL,
    title              VARCHAR(120) NOT NULL UNIQUE,
    amount             DECIMAL(12,2) NOT NULL CHECK (amount > 0),
    seats              INT NOT NULL CHECK (seats > 0),
    min_cgpa           DECIMAL(3,2) NOT NULL DEFAULT 0,
    max_family_income  DECIMAL(12,2) NULL,   -- NULL = no income limit
    min_semester       INT NOT NULL DEFAULT 1,
    department         VARCHAR(100) NULL,    -- NULL = all departments
    deadline           DATE NOT NULL,
    FOREIGN KEY (category_id) REFERENCES scholarship_categories(category_id)
);

CREATE TABLE applications (
    application_id  INT AUTO_INCREMENT PRIMARY KEY,
    student_id      INT NOT NULL,
    scholarship_id  INT NOT NULL,
    applied_on      DATE NOT NULL,
    status          ENUM('Pending','Approved','Rejected') NOT NULL DEFAULT 'Pending',
    reviewed_by     VARCHAR(100),
    reviewed_on     DATETIME,
    remarks         VARCHAR(255),
    UNIQUE (student_id, scholarship_id),
    INDEX idx_status_date (status, applied_on),
    FOREIGN KEY (student_id) REFERENCES students(student_id),
    FOREIGN KEY (scholarship_id) REFERENCES scholarships(scholarship_id)
);

CREATE TABLE application_history (
    history_id      INT AUTO_INCREMENT PRIMARY KEY,
    application_id  INT NOT NULL,
    old_status      VARCHAR(20),
    new_status      VARCHAR(20) NOT NULL,
    changed_at      DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (application_id) REFERENCES applications(application_id)
);

CREATE TABLE awards (
    award_id        INT AUTO_INCREMENT PRIMARY KEY,
    application_id  INT NOT NULL UNIQUE,
    awarded_amount  DECIMAL(12,2) NOT NULL CHECK (awarded_amount > 0),
    award_date      DATE NOT NULL,
    FOREIGN KEY (application_id) REFERENCES applications(application_id)
);

CREATE TABLE disbursements (
    disbursement_id  INT AUTO_INCREMENT PRIMARY KEY,
    award_id         INT NOT NULL,
    amount           DECIMAL(12,2) NOT NULL CHECK (amount > 0),
    paid_on          DATE NOT NULL,
    method           ENUM('Bank Transfer','Cheque','Fee Adjustment') NOT NULL,
    reference_no     VARCHAR(50) NOT NULL UNIQUE,
    status           ENUM('Pending','Paid','Failed') NOT NULL DEFAULT 'Paid',
    FOREIGN KEY (award_id) REFERENCES awards(award_id)
);

CREATE TABLE fee_concessions (
    concession_id    INT AUTO_INCREMENT PRIMARY KEY,
    student_id       INT NOT NULL,
    semester         INT NOT NULL CHECK (semester BETWEEN 1 AND 8),
    concession_type  ENUM('Merit','Need Based','Sibling','Sports','Orphan') NOT NULL,
    percentage       DECIMAL(5,2) NOT NULL CHECK (percentage > 0 AND percentage <= 100),
    approved_on      DATE NOT NULL,
    UNIQUE (student_id, semester, concession_type),
    FOREIGN KEY (student_id) REFERENCES students(student_id)
);

-- ---------------- 2. TRIGGERS AND PROCEDURES ----------------

DELIMITER $$

-- Block applications that do not meet the eligibility criteria
CREATE TRIGGER trg_check_eligibility BEFORE INSERT ON applications
FOR EACH ROW
BEGIN
    IF NOT EXISTS (
        SELECT 1 FROM students s
        JOIN scholarships sc ON sc.scholarship_id = NEW.scholarship_id
        WHERE s.student_id = NEW.student_id
          AND s.cgpa >= sc.min_cgpa
          AND (sc.max_family_income IS NULL OR s.family_income <= sc.max_family_income)
          AND s.semester >= sc.min_semester
          AND (sc.department IS NULL OR s.department = sc.department)
          AND NEW.applied_on <= sc.deadline
    ) THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Student is not eligible or deadline has passed';
    END IF;
END$$

CREATE TRIGGER trg_history_insert AFTER INSERT ON applications
FOR EACH ROW
BEGIN
    INSERT INTO application_history (application_id, new_status)
    VALUES (NEW.application_id, NEW.status);
END$$

CREATE TRIGGER trg_history_update AFTER UPDATE ON applications
FOR EACH ROW
BEGIN
    IF OLD.status <> NEW.status THEN
        INSERT INTO application_history (application_id, old_status, new_status)
        VALUES (NEW.application_id, OLD.status, NEW.status);
    END IF;
END$$

-- Total payments can never exceed the awarded amount
CREATE TRIGGER trg_limit_insert BEFORE INSERT ON disbursements
FOR EACH ROW
BEGIN
    IF NEW.status <> 'Failed' AND
       NEW.amount + (SELECT COALESCE(SUM(amount), 0) FROM disbursements
                     WHERE award_id = NEW.award_id AND status <> 'Failed')
       > (SELECT awarded_amount FROM awards WHERE award_id = NEW.award_id)
    THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Disbursement exceeds awarded amount';
    END IF;
END$$

CREATE TRIGGER trg_limit_update BEFORE UPDATE ON disbursements
FOR EACH ROW
BEGIN
    IF NEW.status <> 'Failed' AND
       NEW.amount + (SELECT COALESCE(SUM(amount), 0) FROM disbursements
                     WHERE award_id = NEW.award_id AND status <> 'Failed'
                       AND disbursement_id <> OLD.disbursement_id)
       > (SELECT awarded_amount FROM awards WHERE award_id = NEW.award_id)
    THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Disbursement exceeds awarded amount';
    END IF;
END$$

CREATE PROCEDURE sp_approve_application(IN p_app_id INT, IN p_reviewer VARCHAR(100))
BEGIN
    DECLARE v_sch INT DEFAULT NULL;
    DECLARE v_status VARCHAR(20);
    DECLARE v_amount DECIMAL(12,2);
    DECLARE v_seats INT;
    DECLARE v_used INT;

    DECLARE EXIT HANDLER FOR SQLEXCEPTION
    BEGIN
        ROLLBACK;
        RESIGNAL;
    END;

    START TRANSACTION;

    SELECT scholarship_id, status INTO v_sch, v_status
    FROM applications WHERE application_id = p_app_id FOR UPDATE;

    IF v_sch IS NULL OR v_status <> 'Pending' THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Application not found or already reviewed';
    END IF;

    SELECT amount, seats INTO v_amount, v_seats
    FROM scholarships WHERE scholarship_id = v_sch FOR UPDATE;

    SELECT COUNT(*) INTO v_used
    FROM awards w JOIN applications a ON a.application_id = w.application_id
    WHERE a.scholarship_id = v_sch;

    IF v_used >= v_seats THEN
        SIGNAL SQLSTATE '45000' SET MESSAGE_TEXT = 'No seats left';
    END IF;

    UPDATE applications
    SET status = 'Approved', reviewed_by = p_reviewer, reviewed_on = NOW()
    WHERE application_id = p_app_id;

    INSERT INTO awards (application_id, awarded_amount, award_date)
    VALUES (p_app_id, v_amount, CURDATE());

    COMMIT;
END$$

CREATE PROCEDURE sp_reject_application(IN p_app_id INT, IN p_reviewer VARCHAR(100),
                                       IN p_remarks VARCHAR(255))
BEGIN
    UPDATE applications
    SET status = 'Rejected', reviewed_by = p_reviewer,
        reviewed_on = NOW(), remarks = p_remarks
    WHERE application_id = p_app_id AND status = 'Pending';

    IF ROW_COUNT() = 0 THEN
        SIGNAL SQLSTATE '45000'
            SET MESSAGE_TEXT = 'Application not found or already reviewed';
    END IF;
END$$

DELIMITER ;

-- ---------------- 3. VIEWS ----------------

CREATE VIEW v_eligible_applicants AS
SELECT sc.scholarship_id, sc.title, s.student_id, s.name, s.department,
       s.semester, s.cgpa, s.family_income
FROM scholarships sc
JOIN students s
  ON s.cgpa >= sc.min_cgpa
 AND (sc.max_family_income IS NULL OR s.family_income <= sc.max_family_income)
 AND s.semester >= sc.min_semester
 AND (sc.department IS NULL OR s.department = sc.department);

CREATE VIEW v_award_summary AS
SELECT sc.scholarship_id, sc.title, sc.seats,
       COUNT(w.award_id) AS awards_given,
       sc.seats - COUNT(w.award_id) AS seats_left,
       COALESCE(SUM(w.awarded_amount), 0) AS total_awarded,
       COALESCE(SUM(p.paid), 0) AS total_paid,
       COALESCE(SUM(w.awarded_amount), 0) - COALESCE(SUM(p.paid), 0) AS balance
FROM scholarships sc
LEFT JOIN applications a ON a.scholarship_id = sc.scholarship_id
LEFT JOIN awards w ON w.application_id = a.application_id
LEFT JOIN (SELECT award_id, SUM(amount) AS paid FROM disbursements
           WHERE status = 'Paid' GROUP BY award_id) p ON p.award_id = w.award_id
GROUP BY sc.scholarship_id, sc.title, sc.seats;

CREATE VIEW v_award_history AS
SELECT s.student_id, s.name, sc.title, w.awarded_amount, w.award_date, a.reviewed_by
FROM awards w
JOIN applications a  ON a.application_id = w.application_id
JOIN students s      ON s.student_id = a.student_id
JOIN scholarships sc ON sc.scholarship_id = a.scholarship_id;

-- Oldest pending application first (FIFO, like the C++ queue)
CREATE VIEW v_pending_queue AS
SELECT a.application_id, a.applied_on, s.name, sc.title
FROM applications a
JOIN students s      ON s.student_id = a.student_id
JOIN scholarships sc ON sc.scholarship_id = a.scholarship_id
WHERE a.status = 'Pending';

-- ---------------- 4. SAMPLE DATA ----------------

INSERT INTO students
(student_id, name, email, department, semester, cgpa, family_income) VALUES
(101,'Ayesha Khan','ayesha@uni.edu.pk','Computer Science',5,3.85,45000),
(102,'Ali Raza','ali@uni.edu.pk','Computer Science',3,3.20,38000),
(103,'Fatima Noor','fatima@uni.edu.pk','Software Engineering',7,3.92,120000),
(104,'Hamza Sheikh','hamza@uni.edu.pk','Electrical Engineering',4,2.75,30000),
(105,'Zainab Ali','zainab@uni.edu.pk','Business Administration',6,3.60,55000),
(106,'Bilal Ahmed','bilal@uni.edu.pk','Computer Science',2,3.05,42000),
(107,'Sana Tariq','sana@uni.edu.pk','Software Engineering',5,3.45,65000),
(108,'Usman Iqbal','usman@uni.edu.pk','Electrical Engineering',6,3.70,90000),
(109,'Mariam Yousuf','mariam@uni.edu.pk','Business Administration',3,2.90,35000),
(110,'Daniyal Hussain','daniyal@uni.edu.pk','Computer Science',8,3.55,200000);

INSERT INTO academic_records (student_id, semester, sgpa, credit_hours) VALUES
(101,3,3.80,18),(101,4,3.90,17),(102,1,3.10,16),(102,2,3.30,17),
(103,5,3.90,18),(103,6,3.95,18),(104,3,2.75,16),(105,5,3.60,15);

INSERT INTO scholarship_categories (category_name, description) VALUES
('Merit','Based on academic performance'),
('Need Based','Based on family income'),
('Departmental','Offered to a specific department'),
('Grant','Special one-time support');

INSERT INTO scholarships
(category_id, title, amount, seats, min_cgpa, max_family_income,
 min_semester, department, deadline) VALUES
(1,'Dean Merit Scholarship',50000,3,3.50,NULL,2,NULL,'2027-01-31'),
(2,'Need Based Support',40000,4,2.50,60000,1,NULL,'2027-01-31'),
(3,'CS Excellence Award',30000,2,3.00,NULL,3,'Computer Science','2027-01-31'),
(4,'Senior Year Grant',35000,2,3.00,150000,7,NULL,'2027-01-31');

INSERT INTO applications (student_id, scholarship_id, applied_on) VALUES
(101,1,'2026-09-01'),
(102,2,'2026-09-03'),
(103,1,'2026-09-05'),
(104,2,'2026-09-08'),
(101,3,'2026-09-10'),
(105,2,'2026-09-12'),
(108,1,'2026-10-02'),
(106,2,'2026-10-05'),
(103,4,'2026-10-09');

CALL sp_approve_application(1,'Dr. Farooq');
CALL sp_approve_application(2,'Dr. Farooq');
CALL sp_approve_application(3,'Dr. Saima');
CALL sp_approve_application(5,'Dr. Saima');
CALL sp_reject_application(6,'Dr. Farooq','Incomplete documents');

INSERT INTO disbursements (award_id, amount, paid_on, method, reference_no, status) VALUES
(1,25000,'2026-10-15','Bank Transfer','TXN-0001','Paid'),
(1,25000,'2026-12-15','Bank Transfer','TXN-0002','Paid'),
(2,20000,'2026-10-16','Cheque','CHQ-0001','Paid'),
(3,50000,'2026-10-20','Fee Adjustment','ADJ-0001','Paid'),
(4,15000,'2026-11-01','Bank Transfer','TXN-0003','Pending');

INSERT INTO fee_concessions
(student_id, semester, concession_type, percentage, approved_on) VALUES
(101,5,'Merit',25,'2026-09-01'),
(104,4,'Need Based',50,'2026-09-05'),
(109,3,'Sibling',15,'2026-09-07');

-- ---------------- 5. DEMO QUERIES ----------------

SELECT * FROM v_eligible_applicants ORDER BY scholarship_id, cgpa DESC;
SELECT * FROM v_award_summary;
SELECT * FROM v_award_history ORDER BY award_date DESC;
SELECT * FROM v_pending_queue ORDER BY applied_on;

-- Merit list
SELECT RANK() OVER (ORDER BY cgpa DESC) AS merit_rank,
       student_id, name, department, cgpa
FROM students;

-- Latest status changes first (LIFO, like the C++ stack)
SELECT * FROM application_history ORDER BY history_id DESC;
