#ifndef TANGOSTD_EXPRESSION_H
#define TANGOSTD_EXPRESSION_H

/* tangostd expression — Go github.com/toulminhq/tangostd/go/expression 대응.
   TANGO 조건식의 원자 판정 rule 22개. 모두 toulmin_verdict_func 꼴이고 언제나 TOULMIN_OK를 돌려준다.
   *out_verdict는 +1(성립) 또는 -1(불성립), *out_evidence는 toulmin_fact 맵
   {Where: "value", Expected: "<연산자>" 또는 "<연산자> <우변 %v>", Actual: value 또는 nil}
   (toulmin_value *, 호출자가 toulmin_value_release로 놓는다). 부정형도 근거를 뒤집지 않는다.

   - 비교는 양쪽을 Go fmt "%v" 꼴 문자열로 바꿔서 한다(int64 5는 "5"와 같고 true는 "true"와 같다).
   - 크기 비교는 양쪽 %v 꼴을 strconv.ParseFloat처럼 읽는다. 읽히지 않거나 NaN·무한이면 성립하지 않는다.
   - nil(NULL, TOULMIN_VALUE_NIL, 데이터가 NULL인 PTR 값)은 비어 있고 아무것과도 같지 않다.
   - value는 toulmin_specs_get으로 읽는다(없음 = 값 없음). target·list는 toulmin_opt_arg(ANY)로 읽는다(없으면 nil).
   - IsIn의 list: StringListSpec(형 태그 "toulmin.StringListSpec"인 PTR 값, 데이터는
     toulmin_new_string_list_spec이 만든 toulmin_spec *)이면 항목과 value %v 꼴을 그대로 비교한다.
     LIST([]any·[]string)이면 원소마다 Equals 규칙으로 비교한다. 그 밖이면 list의 %v 꼴을 쉼표로
     나눠 앞뒤 공백을 떼고 비교한다(빈 항목은 건너뛴다). */

#include <toulmin/toulmin.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Each: pass a pointer to a toulmin_func_entry with do_fn via
   toulmin_value_ptr("toulmin.FuncEntry", &entry, NULL). */
toulmin_error *tangostd_expression_each(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data);
toulmin_status tangostd_expression_matches_pattern(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_count_exceeds(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_has_duplicates(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_has_key(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
        void *user_data, double *out_verdict, void **out_evidence);

/* in: value any */
toulmin_status tangostd_expression_is_empty(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                            void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_empty(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
/* in: value any, target any */
toulmin_status tangostd_expression_equals(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                          void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_not_equals(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
/* strings.EqualFold 대응 대소문자 무시(앞뒤 공백은 떼지 않는다). 근거 연산자는 "equals ignoring case". */
toulmin_status tangostd_expression_equals_ignore_case(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                      void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_not_equals_ignore_case(toulmin_context *ctx, toulmin_spec *const *specs,
                                                          size_t n_specs, void *user_data, double *out_verdict,
                                                          void **out_evidence);
/* in: value any, list any */
toulmin_status tangostd_expression_is_in(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                         void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_in(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                             void *user_data, double *out_verdict, void **out_evidence);
/* in: value any, target any */
toulmin_status tangostd_expression_is_greater_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_greater_than(toulmin_context *ctx, toulmin_spec *const *specs,
                                                       size_t n_specs, void *user_data, double *out_verdict,
                                                       void **out_evidence);
toulmin_status tangostd_expression_is_less_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_less_than(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                    void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_at_least(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_at_least(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                   void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_at_most(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                              void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_at_most(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                                  void *user_data, double *out_verdict, void **out_evidence);
/* in: value any — %v 꼴이 정확히 "true"인지(값 없음은 IsTrue -1, IsNotTrue +1) */
toulmin_status tangostd_expression_is_true(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                           void *user_data, double *out_verdict, void **out_evidence);
toulmin_status tangostd_expression_is_not_true(toulmin_context *ctx, toulmin_spec *const *specs, size_t n_specs,
                                               void *user_data, double *out_verdict, void **out_evidence);

extern const toulmin_registry tangostd_expression_funcs;

#ifdef __cplusplus
}
#endif

#endif /* TANGOSTD_EXPRESSION_H */
