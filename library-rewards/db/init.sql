CREATE DATABASE IF NOT EXISTS library;
USE library;

CREATE TABLE IF NOT EXISTS user_scores (
  user           VARCHAR(30) PRIMARY KEY,
  points         INT NOT NULL DEFAULT 0,
  in_library     TINYINT(1) NOT NULL DEFAULT 0,
  datetime_stamp TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
                 ON UPDATE CURRENT_TIMESTAMP
);

-- 4 students so Gold / Silver / Bronze can be shown
INSERT INTO user_scores (user, points) VALUES
  ('student_c',   0),
  ('student_c2',  20),
  ('student_py',  0),
  ('student_py2', 10);
