const col = (name, type, key = '') => ({ name, type, key });

export const database = {
  name: 'university',
  tables: {
    Students: {
      columns: [col('id', 'INTEGER', 'PK'), col('name', 'TEXT'), col('branch', 'TEXT'), col('year', 'INTEGER')],
      rows: [[1, 'Aarav Shah', 'CE', 2], [2, 'Diya Patel', 'IT', 3], [3, 'Kabir Rao', 'CE', 1], [4, 'Meera Iyer', 'EXTC', 4]],
    },
    Courses: {
      columns: [col('course_id', 'TEXT', 'PK'), col('title', 'TEXT'), col('credits', 'INTEGER')],
      rows: [['CS101', 'Programming', 4], ['CS201', 'Data Structures', 4], ['CS301', 'Databases', 3]],
    },
    Enrollments: {
      columns: [col('student_id', 'INTEGER', 'FK'), col('course_id', 'TEXT', 'FK'), col('grade', 'TEXT')],
      rows: [[1, 'CS101', 'A'], [1, 'CS201', 'B'], [2, 'CS301', 'A'], [3, 'CS101', null]],
    },
  },
};
