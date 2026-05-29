CREATE DATABASE IF NOT EXISTS escola;
USE escola;

CREATE TABLE IF NOT EXISTS alunos (
    id         INT AUTO_INCREMENT PRIMARY KEY,
    nome       VARCHAR(100) NOT NULL,
    matricula  VARCHAR(20)  NOT NULL UNIQUE,
    curso      VARCHAR(80)  NOT NULL,
    nota       FLOAT        NOT NULL
);