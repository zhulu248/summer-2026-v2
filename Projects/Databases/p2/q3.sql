/*

Query 3: Users Who Live Away From Home (12 points)

Public: 6 points • Private: 6 points

Query 3 asks you to identify all of the Fakebook users that no longer live in their hometown. 
For each such user, report their ID, first name, and last name. 
Results should be sorted in ascending order by the users’ ID. 
If a user does not have a current city or a hometown listed, they should not be included in the results. 
If every Fakebook user still lives in his/her hometown, you should return an empty FakebookArrayList.

*/ 

SELECT DISTINCT u.user_id, u.first_name, u.last_name 
FROM Public_Users u 
JOIN Public_User_Current_Cities c
ON u.user_id = c.user_id 
JOIN  Public_User_Hometown_Cities h 
ON u.user_id = h.user_id AND c.current_city_id <> h.hometown_city_id
ORDER BY u.user_id ASC;
