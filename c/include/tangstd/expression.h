#ifndef TANGSTD_EXPRESSION_H
#define TANGSTD_EXPRESSION_H

/* tangstd expression — Go github.com/tangine/tangstd/go/pkg/expression 대응.
   TANGDOWN 조건식의 원자 판정 rule 22개. 모두 tangine_verdict_func 꼴이고 언제나 TANGINE_OK를 돌려준다.
   *out_verdict는 +1(성립) 또는 -1(불성립), *out_evidence는 tangine_fact 맵
   {Where: "value", Expected: "<연산자>" 또는 "<연산자> <우변 %v>", Actual: value 또는 nil}
   (tangine_value *, 호출자가 tangine_value_release로 놓는다). 부정형도 근거를 뒤집지 않는다.

   - 비교는 양쪽을 Go fmt "%v" 꼴 문자열로 바꿔서 한다(int64 5는 "5"와 같고 true는 "true"와 같다).
   - 크기 비교는 양쪽 %v 꼴을 strconv.ParseFloat처럼 읽는다. 읽히지 않거나 NaN·무한이면 성립하지 않는다.
   - nil(NULL, TANGINE_VALUE_NIL, 데이터가 NULL인 PTR 값)은 비어 있고 아무것과도 같지 않다.
   - value는 tangine_specs_get으로 읽는다(없음 = 값 없음). target·list는 tangine_opt_arg(ANY)로 읽는다(없으면 nil).
   - IsIn의 list: StringListSpec(형 태그 "tangine.StringListSpec"인 PTR 값, 데이터는
     tangine_new_string_list_spec이 만든 tangine_spec *)이면 항목과 value %v 꼴을 그대로 비교한다.
     LIST([]any·[]string)이면 원소마다 Equals 규칙으로 비교한다. 그 밖이면 list의 %v 꼴을 쉼표로
     나눠 앞뒤 공백을 떼고 비교한다(빈 항목은 건너뛴다). */

#include <tangine/tangine.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Each: pass a pointer to a tangine_func_entry with do_fn via
   tangine_value_ptr("tangine.FuncEntry", &entry, NULL). */
tangine_error *tangstd_expression_each(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data);
tangine_status tangstd_expression_matches_pattern(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_count_exceeds(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_has_duplicates(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_has_key(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);

/* in: value any */
tangine_status tangstd_expression_is_empty(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_empty(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: value any, target any */
tangine_status tangstd_expression_equals(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_not_equals(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
/* strings.EqualFold 대응 대소문자 무시(앞뒤 공백은 떼지 않는다). 근거 연산자는 "equals ignoring case". */
tangine_status tangstd_expression_equals_ignore_case(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_not_equals_ignore_case(tangine_context *ctx, tangine_spec *const *specs,
                                                          size_t n_specs, void *user_data, double *out_verdict,
                                                          void **out_evidence);
/* in: value any, list any */
tangine_status tangstd_expression_is_in(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_in(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence);
/* in: value any, target any */
tangine_status tangstd_expression_is_greater_than(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_greater_than(tangine_context *ctx, tangine_spec *const *specs,
                                                       size_t n_specs, void *user_data, double *out_verdict,
                                                       void **out_evidence);
tangine_status tangstd_expression_is_less_than(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_less_than(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_at_least(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_at_least(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_at_most(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_at_most(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: value any — %v 꼴이 정확히 "true"인지(값 없음은 IsTrue -1, IsNotTrue +1) */
tangine_status tangstd_expression_is_true(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                           void *user_data, double *out_verdict, void **out_evidence);
tangine_status tangstd_expression_is_not_true(tangine_context *ctx, tangine_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);

extern const tangine_registry tangstd_expression_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGSTD_EXPRESSION_H */
