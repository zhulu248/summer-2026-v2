
-- Fills Users
INSERT INTO Users (user_id, first_name, last_name, year_of_birth, month_of_birth, day_of_birth, gender)
SELECT DISTINCT user_id, first_name, last_name, year_of_birth, month_of_birth, day_of_birth, gender
FROM project1.Public_User_Information;

-- Fills Friends (This will always return the friendship pair (least, greatest))
INSERT INTO Friends (user1_id, user2_id)
SELECT DISTINCT 
       LEAST(user1_id, user2_id) AS first,
       GREATEST(user1_id, user2_id) AS second
FROM project1.Public_Are_Friends
WHERE user1_id != user2_id;


-- Fills Cities
INSERT INTO Cities (city_name, state_name, country_name)
SELECT current_city, current_state, current_country
FROM project1.Public_User_Information
UNION   
SELECT hometown_city, hometown_state, hometown_country
FROM project1.Public_User_Information;

-- Fills User_Current_Cities
INSERT INTO User_Current_Cities (user_id, current_city_id)
SELECT DISTINCT u.user_id, c.city_id
FROM project1.Public_User_Information u
JOIN Cities c
ON u.current_city = c.city_name
AND u.current_state = c.state_name
AND u.current_country = c.country_name;

-- Fills User_Hometown_Cities
INSERT INTO User_Hometown_Cities (user_id, hometown_city_id)
SELECT DISTINCT u.user_id, c.city_id
FROM project1.Public_User_Information u
JOIN Cities c
ON u.hometown_city = c.city_name
AND u.hometown_state = c.state_name
AND u.hometown_country = c.country_name;

-- Fills Programs
INSERT INTO Programs (institution, concentration, degree)
SELECT DISTINCT institution_name, program_concentration, program_degree
FROM project1.Public_User_Information
WHERE institution_name IS NOT NULL
AND program_concentration IS NOT NULL
AND program_degree IS NOT NULL;

-- Fills Education
INSERT INTO Education (user_id, program_id, program_year)
SELECT DISTINCT u.user_id, p.program_id, u.program_year
FROM project1.Public_User_Information u
JOIN Programs p
ON u.institution_name = p.institution
AND u.program_concentration = p.concentration
AND u.program_degree = p.degree;

-- Fills User_Events 
INSERT INTO User_Events
SELECT DISTINCT  e.event_id, e.event_creator_id, e.event_name, e.event_tagline, e.event_description, e.event_host, e.event_type, e.event_subtype, e.event_address, c.city_id, e.event_start_time, e.event_end_time
FROM project1.Public_Event_Information e
JOIN Cities c
ON c.city_name = e.event_city 
AND c.state_name = e.event_state
AND c.country_name = e.event_country;


SET AUTOCOMMIT OFF;

-- Fills Albums
INSERT INTO Albums
SELECT DISTINCT album_id, owner_id, album_name, album_created_time, album_modified_time, album_link, album_visibility, cover_photo_id
FROM project1.Public_Photo_Information;

-- Fills Photos
INSERT INTO Photos
SELECT DISTINCT photo_id, album_id, photo_caption, photo_created_time, photo_modified_time, photo_link
FROM project1.Public_Photo_Information;

COMMIT;
SET AUTOCOMMIT ON;

-- Fills Tags
INSERT INTO Tags 
SELECT DISTINCT photo_id, tag_subject_id, tag_created_time, tag_x_coordinate, tag_y_coordinate
FROM project1.Public_Tag_Information;






